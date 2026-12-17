#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "InterfaceScale.hpp"

#include "Asset/Font.hpp"
#include "Asset/Shader.hpp"
#include "Asset/Sound.hpp"
#include "Asset/Surface.hpp"
#include "ErrorDialog.hpp"
#include "Generated/Scripts.hpp"
#include "Render/GLWidget.hpp"
#include "Render/GraphicsApiHandler.hpp"
#include "Render/GpuProfiler.hpp"
#include "Render/PrimitiveRenderer.hpp"
#include "Render/Raycast.hpp"
#include "Render/TexturePage.hpp"
#include "Render/VertexBufferRenderer.hpp"
#include "UI/NativeDialogTheme.hpp"
#include <QCursor>
#include "Launch/OpenRequest.hpp"
#include <QLocalSocket>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QSplashScreen>
#include <QPainter>
#include <QPixmap>
#include <QLabel>
#include <memory>
#include <QEventLoop>

#include <cstring>
#include <iostream>

#include <QDesktopWidget>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkInterface>
#include <QProcess>
#include <QScreen>
#include <QSslConfiguration>
#include <QStyle>
#include <QTimer>

#ifdef OS_WINDOWS
#define USE_GPU 1
typedef unsigned long DWORD;
extern "C" __declspec(dllexport) DWORD NvOptimusEnablement = USE_GPU;
extern "C" __declspec(dllexport) DWORD AmdPowerXpressRequestHighPerformance = USE_GPU;
#endif

int main(int argc, char* argv[])
{
	for (int a = 1; a < argc; a++)
	{
		if (std::strcmp(argv[a], "--version") == 0)
		{
			std::cout << "MotionForge " << MOTIONFORGE_VERSION << std::endl;
			return 0;
		}
	}

	CppProject::AppHandler* app = new CppProject::AppHandler(argc, argv);
	int result = app->Run();
	const bool restart = app->restartRequested;
	const QString originalError = app->fatalError;
	if (restart)
	{
		// Run has joined the workers and finished pending cache writes
        app->ReleaseSingleInstance();
		QProcess process;
		process.setProgram(QCoreApplication::applicationFilePath());
		process.setArguments(QStringList{});
		process.setWorkingDirectory(QCoreApplication::applicationDirPath());
		if (!process.startDetached())
		{
			CppProject::ErrorDialog::ShowRestartFailure(process.errorString(), originalError);
			result = 1;
		}
	}
	delete app;
	return result;
}

namespace CppProject
{
	AppHandler* AppHandler::handler = nullptr;
	Random::ThreadData Random::threadData[OPENMP_MAX_THREADS];
	IntType Printer::indent = 0;

	void PackCacheFinishWrites();

	AppHandler::AppHandler(int& argc, char* argv[])
	{
		handler = this;

		try
		{
			// Initialize string table
			StringType::AddQThread(QThread::currentThread());
			VecType::AddQThread(QThread::currentThread());
			StringType::AddGMLStrings();

			// Parse args
			for (int a = 1; a < argc; a++)
			{
				QString arg = argv[a];
				QString nextArg = (a + 1 < argc) ? argv[a + 1] : "";

				if (arg == "--gfx")
				{
					nextArg = nextArg.toLower();

				#if OS_WINDOWS
					if (nextArg == "d3d" || nextArg == "d3d11")
						gfxApi = GfxApi::D3D11;
					else
				#endif

					if (nextArg == "gl" || nextArg == "opengl")
						gfxApi = GfxApi::OpenGL;
					else
						FATAL("Unknown graphics API: " + nextArg);
					
					a++;
					
					continue;
				}
				else if (arg == "--saveShaders" && !RELEASE_MODE)
				{
					Shader::saveConverted = true;
					continue;
				}
				else if (arg == "--gpuProfile")
				{
				#if OS_WINDOWS
					GpuProfiler::Get().enabled = true;
				#endif
					continue;
				}
				else if (arg == "--test" && !RELEASE_MODE)
					headless = true;

				args.append(arg);
			}

			// Create graphics API handler
			new GraphicsApiHandler;

			// Disable DPI scaling
			QCoreApplication::setAttribute(Qt::AA_DisableHighDpiScaling);

			// Create application
			QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
			new QApplication(argc, argv);
			MotionForge::Ui::InstallNativeUi(qApp);
			QCoreApplication::setApplicationName(PROJECT_NAME);
			QCoreApplication::setApplicationVersion(MOTIONFORGE_VERSION);
			QApplication::setWindowIcon(QIcon(":/Icons/appicon.png"));
            // Acquire before certificate, log, renderer or cache initialization.
            // A second click cannot start a competing session.
            if (!headless && !AcquireSingleInstance())
            {
                duplicateLaunch = true;
                return;
            }
            std::unique_ptr<QSplashScreen> splash;
            if (!headless)
            {
                QPixmap background(500, 208);
                background.fill(QColor("#181c26"));
                QPainter painter(&background);
                painter.setRenderHint(QPainter::Antialiasing);
                QPixmap brand(":/Icons/appicon.png");
                if (!brand.isNull()) painter.drawPixmap(28, 30, brand.scaled(58,58,Qt::KeepAspectRatio,Qt::SmoothTransformation));
                QFont title = QApplication::font(); title.setPixelSize(26); title.setBold(true);
                painter.setFont(title); painter.setPen(QColor("#eff2f7"));
                painter.drawText(QRect(106,27,360,36), Qt::AlignLeft|Qt::AlignVCenter, "MotionForge");
                title.setPixelSize(13); title.setBold(false); painter.setFont(title); painter.setPen(QColor("#a9b5c5"));
                painter.drawText(QRect(106,64,360,24), Qt::AlignLeft|Qt::AlignVCenter, "Animation studio");
                painter.setPen(QColor("#343b49")); painter.drawLine(28,155,472,155);
                painter.end();
                splash = std::make_unique<QSplashScreen>(background);
                splash->showMessage("Starting MotionForge…", Qt::AlignBottom | Qt::AlignHCenter, QColor("#d3dbe6"));
                splash->show();
                qApp->processEvents(QEventLoop::ExcludeUserInputEvents);
            }

			// Initialize HTTPS certificates while startup loads the application assets
			QThread* sslThread = QThread::create([]
			{
				QSslConfiguration::defaultConfiguration();
			});
			threads.append(sslThread);
			sslThread->start();

			// Set working directory
		#if RELEASE_MODE
			gmlGlobal::working_directory = QCoreApplication::applicationDirPath() + "/";
			gmlGlobal::debug_mode = false;
		#else
			DEBUG("Debug mode enabled");
			gmlGlobal::working_directory = QDir::currentPath() + "/";
			gmlGlobal::debug_mode = true;
		#endif
			diagnosticLogPath = log_file_get().QStr();

			// Set paths
			QDir().mkpath(user_directory_get());
			QDir().mkpath(projects_directory_get());

			// Cycle logs
			StringType prevLog = log_file_get();
			if (file_exists_lib(prevLog))
			{
				StringType prevLogDest = filename_change_ext(log_file_get(), ".previous.txt");
				file_delete_lib(prevLogDest);
				file_rename_lib(prevLog, prevLogDest);
			}

			DEBUG("MotionForge version " + version_get());

		#if OS_WINDOWS
		#ifdef _WIN64
			DEBUG("Platform: Windows x64");
			DEBUG("Executable: 64-bit");
		#else
			DEBUG("Platform: Windows x86");
			DEBUG("Executable: 32-bit");
		#endif
			DEBUG("Graphics API: " + QString(IS_D3D11 ? "D3D11" : "OpenGL"));
		#elif OS_MAC
			DEBUG("Platform: MacOS");
		#else
			DEBUG("Platform: Linux");
		#endif

			DEBUG("OS: " + os_get());
			DEBUG("working_directory: " + gmlGlobal::working_directory);
			DEBUG("user_directory: " + user_directory_get());
			DEBUG("DPI: " + NumStr(qApp->desktop()->logicalDpiX()));

			omp_set_num_threads(std::min(omp_get_max_threads(), OPENMP_MAX_THREADS));
			DEBUG("OpenMP max threads: " + NumStr(omp_get_max_threads()));

			// Create temporary folder
			StringType fileDir = file_directory_get();
			if (QDir(fileDir).exists())
				DEBUG("Using file directory " + fileDir);
			else if (QDir().mkdir(fileDir))
				DEBUG("Created file directory " + fileDir);
			else
				FATAL("Could not create file directory " + fileDir);

			QString mcDir = minecraft_java_directory_get();
			if (QDir(mcDir).exists())
				DEBUG("Minecraft Java location: " + mcDir);
			else
				DEBUG("Minecraft Java not found");

			// Set globals
			gmlGlobal::delta_time = 1.0;
			gmlGlobal::GM_runtime_version = "NA";
			gmlGlobal::async_load = ds_map_create();
			targetFps = 60;
			fpsLastUpdate = QDateTime::currentDateTime();
			startTime = QDateTime::currentDateTime().toMSecsSinceEpoch();

			// Map cursors
			cursorMap[cr_none] = Qt::BlankCursor;
			cursorMap[cr_default] = Qt::ArrowCursor;
			cursorMap[cr_beam] = Qt::IBeamCursor;
			cursorMap[cr_drag] = Qt::ClosedHandCursor;
			cursorMap[cr_size_nesw] = Qt::SizeBDiagCursor;
			cursorMap[cr_size_ns] = Qt::SizeVerCursor;
			cursorMap[cr_size_nwse] = Qt::SizeFDiagCursor;
			cursorMap[cr_size_we] = Qt::SizeHorCursor;
			cursorMap[cr_size_all] = Qt::SizeAllCursor;
			cursorMap[cr_handpoint] = Qt::PointingHandCursor;

			// Map Qt/GML key codes
			keyMap[Qt::Key_Alt] = vk_alt;
			keyMap[Qt::Key_Control] = vk_control;
			keyMap[Qt::Key_Shift] = vk_shift;
			keyMap[Qt::Key_Backspace] = vk_backspace;
			keyMap[Qt::Key_Delete] = vk_delete;
			keyMap[Qt::Key_Down] = vk_down;
			keyMap[Qt::Key_End] = vk_end;
			keyMap[Qt::Key_Return] = keyMap[Qt::Key_Enter] = vk_enter;
			keyMap[Qt::Key_Escape] = vk_escape;
			keyMap[Qt::Key_F1] = vk_f1;
			keyMap[Qt::Key_F2] = vk_f2;
			keyMap[Qt::Key_F3] = vk_f3;
			keyMap[Qt::Key_F4] = vk_f4;
			keyMap[Qt::Key_F5] = vk_f5;
			keyMap[Qt::Key_F6] = vk_f6;
			keyMap[Qt::Key_F7] = vk_f7;
			keyMap[Qt::Key_F8] = vk_f8;
			keyMap[Qt::Key_F9] = vk_f9;
			keyMap[Qt::Key_F10] = vk_f10;
			keyMap[Qt::Key_F11] = vk_f11;
			keyMap[Qt::Key_F12] = vk_f12;
			keyMap[Qt::Key_Home] = vk_home;
			keyMap[Qt::Key_Insert] = vk_insert;
			keyMap[Qt::Key_Left] = vk_left;
			keyMap[Qt::Key_multiply] = vk_multiply;
			keyMap[Qt::Key_PageDown] = vk_pagedown;
			keyMap[Qt::Key_PageUp] = vk_pageup;
			keyMap[Qt::Key_Pause] = vk_pause;
			keyMap[Qt::Key_Print] = vk_printscreen;
			keyMap[Qt::Key_Right] = vk_right;
			keyMap[Qt::Key_Space] = vk_space;
			keyMap[Qt::Key_Tab] = vk_tab;
			keyMap[Qt::Key_Up] = vk_up;

			// Initialize D3D11 manually, OpenGL manually only when headless
		#if OS_WINDOWS
			if (IS_D3D11)
				GFX->Init();
		#endif
			if (IS_OPENGL && headless)
				GFX->Init();

			// Initialize audio
			audio.Init();

			if (headless)
			{
				if (!GFX->StartOffScreenRender())
					FATAL("Could not start headless rendering");
				
				headlessSurface = new Surface({ 1, 1 });
			}
			else
            {
                // The loading screen becomes visible instead of leaving a
                // minimized window while assets and shaders initialize.
                AddWindow(QRect(80, 80, 640, 420));
                splash->hide();
            }
		}
		catch (const QString& ex)
		{
			HandleFatalError(ex);
		}
	}

    bool AppHandler::AcquireSingleInstance()
    {
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        if (directory.isEmpty() || !QDir().mkpath(directory)) FATAL("Cannot create MotionForge launch lock directory");
        const auto serverName = QString("MotionForge-") +
            QString::fromLatin1(QCryptographicHash::hash(directory.toUtf8(), QCryptographicHash::Sha256).toHex().left(24));
        launchLock = std::make_unique<QLockFile>(QDir(directory).filePath("editor.lock"));
        if (!launchLock->tryLock(0))
        {
            if (launchLock->error() != QLockFile::LockFailedError)
                FATAL("Cannot acquire MotionForge launch lock");
            const auto file = MotionForge::Launch::startupFile(QCoreApplication::arguments());
            QLocalSocket socket;
            // The primary creates its listener before loading assets. Retry
            // briefly only during the small lock-to-listen interval.
            for (int attempt=0; attempt<8; ++attempt)
            {
                socket.abort();
                socket.connectToServer(serverName);
                if (socket.waitForConnected(100))
                {
                    const auto data = QJsonDocument(QJsonObject{{"file",file}}).toJson(QJsonDocument::Compact)+"\n";
                    if (socket.write(data)==data.size() &&
                        (socket.bytesToWrite()==0 || socket.waitForBytesWritten(200)))
                        return false;
                }
                QThread::msleep(25);
            }
            if (!file.isEmpty())
                QMessageBox::warning(nullptr,"MotionForge","MotionForge is already starting or running. Open the file from its Home screen when it is ready.");
            return false;
        }
        launchServer = new QLocalServer(this);
        launchServer->setSocketOptions(QLocalServer::UserAccessOption);
        QLocalServer::removeServer(serverName);
        if (!launchServer->listen(serverName)) FATAL("Cannot initialize MotionForge single-instance listener");
        connect(launchServer, &QLocalServer::newConnection, this, [this]
        {
            while (launchServer->hasPendingConnections())
            {
                auto* socket = launchServer->nextPendingConnection();
                socket->setReadBufferSize(65536);
                auto handle = [this,socket]
                {
                    if (!socket->canReadLine())
                    {
                        if (socket->bytesAvailable()>=65536) socket->abort();
                        return;
                    }
                    const auto data = socket->readLine(65536);
                    const auto doc = QJsonDocument::fromJson(data);
                    if (doc.isObject())
                    {
                        const auto path = doc.object().value("file").toString();
                        const auto file = MotionForge::Launch::startupFile({"MotionForge","--open",path});
                        if (!file.isEmpty() && !forwardedFiles.contains(file) && forwardedFiles.size()<16)
                            forwardedFiles.append(file);
                        if (mainWindow)
                        {
                            if (mainWindow->isMinimized()) mainWindow->ShowNormal();
                            mainWindow->raise();
                            mainWindow->activateWindow();
                        }
                    }
                    socket->disconnectFromServer();
                };
                connect(socket,&QLocalSocket::readyRead,this,handle);
                connect(socket,&QLocalSocket::disconnected,socket,&QObject::deleteLater);
                QTimer::singleShot(3000,socket,[socket]{socket->abort();});
                handle();
            }
        });
        return true;
    }

    void AppHandler::ReleaseSingleInstance()
    {
        if (launchServer) { launchServer->close(); delete launchServer; launchServer=nullptr; }
        if (launchLock && launchLock->isLocked()) launchLock->unlock();
    }

	AppHandler::~AppHandler()
	{
        ReleaseSingleInstance();
		StringType::qThreadActive = false;
		handler = nullptr;
	}

	int AppHandler::Run()
	{
        if (duplicateLaunch) return 0;
		// An exit request made before exec() would otherwise be lost
		int result = 1;
		if (!fatalExit && qApp)
		{
			eventLoopRunning = true;
			result = qApp->exec();
			eventLoopRunning = false;
		}
		stepTimer.stop();

	#if OS_WINDOWS
		if (!result)
			GpuProfiler::Get().Finish();
	#endif

		// Wait for all threads to finish
		for (QThread* thread : threads)
		{
			thread->wait();
			delete thread;
		}

		threads.clear();
		PackCacheFinishWrites();

		return result;
	}

	void AppHandler::HandleFatalError(const QString& error)
	{
		fatalExit = true;
		fatalError = error;
		blocked = true;
		stepTimer.stop();
		std::cerr << "[FATAL ERROR] " << error.toStdString() << std::endl;

		// A native modal loop must not redraw the failed scene in the background
		for (AppWindow* win : windows)
		{
			win->setUpdatesEnabled(false);
			if (win->glWidget)
				win->glWidget->widgetRender = false;
		}

		// Argument parsing can fail before QApplication exists
		if (qApp && !headless)
		{
			ErrorDialog dialog(error, diagnosticLogPath, mainWindow);
			dialog.exec();
			restartRequested = dialog.RestartRequested();
		}
		if (qApp && eventLoopRunning)
			qApp->exit(1);
	}

	void AppHandler::LoadAssets()
	{
		if (prRenderer)
			return;

		DEBUG("Load assets");

		// Create renderers
		prRenderer = new PrimitiveRenderer;
		vbRenderer = new VertexBufferRenderer;
		worldRaycast = new Raycast;

		// Reserve UI and resource texture pages before loading assets
		texture_page_set_current(texture_page_create());
		texture_page_create();

		// Load sprites and shaders into memory
		Shader::Init();
		Asset::Load();

		// GPU settings
		gpu_set_blendenable(true);
		gpu_set_blendmode(bm_normal);
		gpu_set_ztestenable(false);
		gpu_set_zwriteenable(false);
		gpu_set_cullmode(cull_counterclockwise);

		DEBUG("Resources loaded");

		// Start application loop
		fpsSampleStart = std::chrono::steady_clock::now();
		fpsSampleFrames = 0;
		gmlGlobal::fps = 0;
		stepDeadline = fpsSampleStart + std::chrono::milliseconds(10);
		frameTimer.Reset();

		stepTimer.start(10, Qt::PreciseTimer, this);
	}

	AppWindow* AppHandler::AddWindow(QRect rect, IntType id, AppWindow* from)
	{
		// Create main window
		AppWindow* win = new AppWindow(id);
		mouseWindow = win;
		windows.append(win);

		// Set as main
		if (!mainWindow)
			mainWindow = win;

		if (rect == QRect()) // Show minimized if no rect given
			win->showMinimized();
		
		else if (from) // Show relative to a window
		{
			win->setGeometry(from->x() + rect.x(), from->y() + rect.y() + QApplication::style()->pixelMetric(QStyle::PM_TitleBarHeight) + 4, rect.width(), rect.height());
			win->ShowNormal();
		}
		else
		{
			win->setGeometry(rect);
			win->ShowNormal();
		}

		win->UpdateSize();
		
		return win;
	}

	void AppHandler::UpdateInterfaceScale()
	{
		if (headless || !mainWindow)
			return;

		// A 75% interface still has room for the editor and Settings on a small window
		QScreen* screen = mainWindow->screen();
		QSize available = screen ? screen->availableGeometry().size() : QSize(720, 405);
		QSize minimum(std::min(720, available.width()), std::min(405, available.height()));
		if (mainWindow->minimumSize() != minimum)
			mainWindow->setMinimumSize(minimum);

		RealType next = InterfaceScale::Applied(requestedScale, interface_scale_default_get(), mainWindow->width(), mainWindow->height());
		if (next == scale)
			return;

		// Complete an active click or drag before changing its coordinate system
		for (AppWindow* win : windows)
		{
			if (win->mouseLocked)
				return;
			for (BoolType down : win->mouseDown)
				if (down)
					return;
		}

		scale = next;
		for (AppWindow* win : windows)
		{
			// Avoid reinterpreting a locked drag's old coordinates at a different scale
			win->mouseLastPos = win->mousePos;
			win->mouseLockWinPos = win->ToInterface(win->mousePos);
		}
		if (global::_app && mouseWindow)
		{
			QPointF position = mouseWindow->ToInterface(mouseWindow->mousePos);
			global::_app->mouse_current_x = std::floor(position.x());
			global::_app->mouse_current_y = std::floor(position.y());
		}
	}

	void AppHandler::timerEvent(QTimerEvent* event)
	{
		stepTimer.stop();
		if (fatalExit)
			return;

	#if OS_WINDOWS
		GpuProfiler::Get().Collect();
	#endif

		auto stepStart = std::chrono::steady_clock::now();
		BoolType loading = (!headless && global::_app && load_active());
		BoolType drawFrame = (!loading || stepStart >= loadDrawDeadline);
		BoolType loadMore = false;

		// Measure the full interval between update steps
		if (drawFrame)
		{
			gmlGlobal::delta_time = frameTimer.ElapsedMs() * 1000.0;
			frameTimer.Reset();
			loadDrawDeadline = stepStart + std::chrono::milliseconds(33);
		}
		
		audio.Update();
		Sound::UpdateLoads();
		if (!headless && mainWindow && fullscreenRequest >= 0 && !mainWindow->mouseLocked && !mainWindow->mouseDown.values().contains(true))
		{
			BoolType enabled = fullscreenRequest != 0;
			fullscreenRequest = -1;
			mainWindow->SetFullscreen(enabled);
		}
		UpdateInterfaceScale();

		// Debug
		if (drawFrame && keyboard_check_pressed(vk_f6) && !RELEASE_MODE)
		{
			move_all_to_texture_page();
			TexturePage::Debug();
		}

		QVector<AppWindow*> activeWindows = windows;
		if (headless)
			activeWindows = { nullptr };
		else if (!drawFrame)
			activeWindows = { mainWindow };

		// Loop through opened windows or a single headless render target
		for (AppWindow* win : activeWindows)
		{
			if (win && (win->closing || !win->PrepareRender()))
				continue;

			currentWindow = win;

			// Set mouse to widget window
			if (win && mouseWindow == win)
			{
				if(!win->mouseLocked && win->centralWidget())
					win->mousePos=win->centralWidget()->mapFromGlobal(QCursor::pos());
				if (AppWin->mouseLocked)
				{
					QPointF winPos = win->mouseLockWinPos + win->ToInterface(win->mousePos - win->mouseLastPos);
					gmlGlobal::mouse_x = std::floor(winPos.x());
					gmlGlobal::mouse_y = std::floor(winPos.y());
				}
				else
				{
					QPointF winPos = win->ToInterface(win->mousePos);
					gmlGlobal::mouse_x = std::floor(winPos.x());
					gmlGlobal::mouse_y = std::floor(winPos.y());
				}
			}
			else
				gmlGlobal::mouse_x = gmlGlobal::mouse_y = -1;

			if (!GFX->StartOffScreenRender())
				continue;
			
			GFX->surface = win ? win->GetSurface() : headlessSurface;
			GFX->surface->BeginUse(win ? win->InterfaceSize() : QSize());

			if (drawFrame)
				GFX->ClearDepth();
			
			GFX->shader = PR->GetShader();
			GFX->shader->BeginUse();

			// Run application
			try
			{
				// Start
				if (!global::_app)
				{
					new app;
					app_event_create(global::_app->id);
				}

				// Load resources
				if (loading && win == mainWindow)
					loadMore = load_update();
				
				if (drawFrame)
				{
					app_event_step(global::_app->id);
					app_event_draw(global::_app->id);
				}
			}
			catch (AppEndRequest)
			{
				DEBUG("App end requested");

				GFX->shader->EndUse();
				GFX->surface->EndUse();
				
				if (win)
				{
					mainWindow->closing = true;
					mainWindow->close();
				}
				else
					qApp->exit();
				
				return;
			}
			catch (const QString& ex)
			{
				HandleFatalError(ex);
				return;
			}

			GFX->SubmitBatch();

			GFX->shader->EndUse();
			GFX->surface->EndUse();

			if (win && drawFrame)
			{
				win->mouseWheel = 0;
				win->mouseLastPos = win->mousePos;
				if (win->mouseUnlock)
					win->mouseLocked = win->mouseUnlock = false;

				win->Present();
				win->UpdateSize();
			}
		}

		if (drawFrame)
			VB->EndFrame();

		currentWindow = mainWindow;
		blocked = false;

		// Wait between loading batches
		if (!drawFrame)
		{
			int delay = 0;
			if (!loadMore && load_active())
				delay = 33;
			stepTimer.start(delay, Qt::PreciseTimer, this);
			
			return;
		}

		// Reset pressed & release key states
		for (IntType key : keyStateMap.keys())
			keyStateMap[key].pressed = keyStateMap[key].released = false;
		
		for (IntType key : keyWinStateMap.keys())
			keyWinStateMap[key].pressed = keyWinStateMap[key].released = false;
		
		keyStateMap[vk_nokey].pressed = keyStateMap[vk_nokey].released = true;

		// Add new window(s)
		if (!headless && global::_app->window_state == "")
		{
			for (const AddedWindow& addWin : addedWindows)
			{
				AppWindow* win = AddWindow(addWin.rect, addWin.id, addWin.from);
				if (addWin.maximize)
					win->Maximize();
			}

			addedWindows.clear();
		}

		// Measure completed frames
		auto fpsNow = std::chrono::steady_clock::now();
		fpsSampleFrames++;
		
		double fpsElapsed = std::chrono::duration<double>(fpsNow - fpsSampleStart).count();
		if (fpsElapsed >= 1.0)
		{
			gmlGlobal::fps = std::clamp(IntType(fpsSampleFrames / fpsElapsed + 0.5), IntType(0), targetFps);
			fpsSampleFrames = 0;
			fpsSampleStart = fpsNow;
		}

		// Update fps every second
		if (fpsLastUpdate.msecsTo(QDateTime::currentDateTime()) > 1000)
		{
			// Measure processing time directly, excluding the variable timer delay
			double elapsedMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - stepStart).count();
			if (elapsedMs > 0.0)
				gmlGlobal::fps_real = 1.0 / (elapsedMs / 1000.0);

			fpsLastUpdate = QDateTime::currentDateTime();

			// Clean unused data
			VecType::CleanHeapData();
			Font::CleanUnused();
			Mesh<>::CleanBuffers();
			StringType::GetCurrentQThreadData()->mainTable.Clean();

			// Reload shader when debugging
			Shader::CheckReload();
		}

		// Delete finished sounds
		SoundInstance::CleanSounds();

		// Loading throughput is independent of the normal frame limit
		if (!headless && load_active())
		{
			int delay = 0;
			if (!loadMore)
				delay = 33;
			stepTimer.start(delay, Qt::PreciseTimer, this);
			
			return;
		}

		// Wait only for the remaining frame budget, preserving fractional milliseconds
		auto stepNow = std::chrono::steady_clock::now();
		auto stepBudget = std::chrono::duration<double>(1.0 / std::max(IntType(1), targetFps));
		stepDeadline += std::chrono::duration_cast<std::chrono::steady_clock::duration>(stepBudget);
		if (stepDeadline < stepNow)
			stepDeadline = stepNow; // Do not accumulate catch-up frames after a slow frame or dialog
		
		auto stepDelay = std::chrono::ceil<std::chrono::milliseconds>(stepDeadline - stepNow);
		stepTimer.start(int(stepDelay.count()), Qt::PreciseTimer, this);
	}

	IntType AppHandler::GetMsec() const
	{
		return QDateTime::currentDateTime().toMSecsSinceEpoch() - startTime;
	}

	int AppHandler::ExecDialog(QDialog* dialog)
	{
		if (headless)
		{
			WARNING("Modal dialog requested while headless");
			// Dialog ownership remains with the caller, including stack dialogs.
			return QDialog::Rejected;
		}

		const BoolType wasBlocked = blocked;
		const bool timerWasActive = stepTimer.isActive();
		if (timerWasActive)
			stepTimer.stop();
		GFX->SubmitBatch();

		// Clear keys
		for (IntType key : keyStateMap.keys())
			keyStateMap[key] = {};
		
		for (IntType key : keyWinStateMap.keys())
			keyWinStateMap[key] = {};

		blocked = true;

		MotionForge::Ui::DialogTheme theme;
		theme.scale = scale;
		if (global::_app && !global::_app->startup_error)
		{
			theme.background = GFX->IntToQColor(global::c_level_middle);
			theme.panel = GFX->IntToQColor(global::c_level_top);
			theme.input = GFX->IntToQColor(global::c_input_background);
			theme.text = MotionForge::Ui::Blend(theme.background, GFX->IntToQColor(global::c_text_main), global::a_text_main);
			theme.secondary = MotionForge::Ui::Blend(theme.background, GFX->IntToQColor(global::c_text_secondary), global::a_text_secondary);
			theme.border = MotionForge::Ui::Blend(theme.background, GFX->IntToQColor(global::c_border), global::a_border);
			theme.accent = GFX->IntToQColor(global::c_accent);
			theme.accentText = GFX->IntToQColor(global::c_button_text);
		}
		if (mainWindow && !dialog->parentWidget())
			dialog->setParent(mainWindow, dialog->windowFlags());
		MotionForge::Ui::ApplyDialogTheme(dialog, theme);

		// A native flip-model swapchain is not reliably captured by grabWindow.
		// Read the actual editor render surface instead, and never repaint the
		// D3D child with a screenshot of the desktop backing store.
		std::unique_ptr<QLabel> backdrop;
		if (!wasBlocked && mainWindow && mainWindow->isVisible() &&
			mainWindow->centralWidget() && !QApplication::activeModalWidget())
		{
			Surface* frame = mainWindow->GetSurface();
			if (IS_OPENGL && mainWindow->glWidget)
			{
				auto* gl = mainWindow->glWidget;
				Surface* previous = gl->swapchain[1 - gl->swapchainIndex];
				if (previous && !previous->size.isEmpty()) frame = previous;
			}
			QImage image;
			if (frame && !frame->size.isEmpty() &&
				qint64(frame->size.width()) * frame->size.height() <= 4096LL * 4096 &&
				GFX->StartOffScreenRender())
				image = frame->ToImage().convertToFormat(QImage::Format_RGB32);
			if (!image.isNull() || IS_OPENGL)
			{
				QWidget* canvas = mainWindow->centralWidget();
				backdrop = std::make_unique<QLabel>(canvas);
				if (IS_D3D11)
					backdrop->setAttribute(Qt::WA_NativeWindow);
				backdrop->setGeometry(canvas->rect());
				backdrop->setAttribute(Qt::WA_TransparentForMouseEvents);
				backdrop->setFocusPolicy(Qt::NoFocus);
				backdrop->setStyleSheet("background:" + theme.background.name() + ";");
				if (!image.isNull())
				{
					backdrop->setPixmap(QPixmap::fromImage(image));
					backdrop->setScaledContents(true);
				}
				backdrop->show();
				backdrop->raise();
			}
		}
		int res = dialog->exec();
		backdrop.reset();

		// Reacquire the offscreen context before returning to interrupted GML.
		// Restore the prior pause state even when a dialog was invoked from a
		// native dock between frames; the next present must not skip a buffer.
		GFX->StartOffScreenRender();
		blocked = wasBlocked;
		if (!blocked && !fatalExit)
		{
			if (mainWindow && mainWindow->glWidget)
				mainWindow->glWidget->update();
			if (timerWasActive)
				stepTimer.start(0, Qt::PreciseTimer, this);
		}

		return res;
	}

	void AppHandler::SetKeyDown(QKeyEvent* event, BoolType down)
	{
		if (down && !event->isAutoRepeat() && event->key() == Qt::Key_F11 &&
			event->modifiers() == Qt::NoModifier && mainWindow && mainWindow->isActiveWindow() &&
			!QApplication::activeModalWidget())
		{
			BoolType fullscreen = fullscreenRequest >= 0 ? fullscreenRequest != 0 : mainWindow->isFullScreen();
			fullscreenRequest = fullscreen ? 0 : 1;
			return;
		}

		QVector<IntType> keys = {};
		switch (event->key())
		{
			case Qt::Key_Alt:		keys = { vk_alt, vk_ralt, vk_lalt }; break;
			case Qt::Key_Control:	keys = { vk_control, vk_rcontrol, vk_lcontrol }; break;
			case Qt::Key_Shift:		keys = { vk_shift, vk_rshift, vk_lshift }; break;
			default:
			{
				if (keyMap.contains(event->key())) // Mapped key
					keys = { keyMap.value(event->key()) };
				else if (event->key() > 255 || event->modifiers() & Qt::ShiftModifier) // Unicode key pressed or shift
					keys = { event->nativeVirtualKey() };
				else
					keys = { event->key() };
				
				break;
			}
		}

		// Update key states
		for (IntType key : keys)
			keyStateMap[key].SetDown(down);

		// Set last key
		if (keys.length() && down)
			gmlGlobal::keyboard_lastkey = keys[0];

		// Update vk_nokey/vk_anykey down state
		keyStateMap[vk_nokey].down = true;
		keyStateMap[vk_anykey].down = false;

		QHashIterator<IntType, KeyState> it(keyStateMap);
		while (it.hasNext())
		{
			it.next();
			if (it.key() == vk_nokey || !it.value().down)
				continue;
			
			keyStateMap[vk_nokey].down = false;
			keyStateMap[vk_anykey].down = true;
			
			break;
		}

	#if DEBUG_MODE && 0
		QString keyStr = "";
		for (IntType key : keys)
			keyStr += NumStr(key) + " ";
		DEBUG(QString(down ? "KeyPress" : "KeyRelease") + " key=" + NumStr(event->key()) + ", nativeVirtualKey=" + NumStr(event->nativeVirtualKey()) + ", nativeScanCode=" + NumStr(event->nativeScanCode()) + " => " + keyStr);
	#endif
	}

	void AppHandler::SetWinKeyDown(IntType keyCode, BoolType down)
	{
	#if OS_WINDOWS
		IntType key = 0;
		switch (keyCode)
		{
			case 312:	key = vk_ralt; break;
			case 56:	key = vk_lalt; break;
			case 285:	key = vk_rcontrol; break;
			case 29:	key = vk_lcontrol; break;
			case 54:	key = vk_rshift; break;
			case 42:	key = vk_lshift; break;
		}

		if (key)
		{
			keyWinStateMap[key].SetDown(down);

			// Set last key
			if (down)
				gmlGlobal::keyboard_lastkey = key;
		}
	#endif
	}

	void AppHandler::KeyState::SetDown(BoolType down)
	{
		if (down && !this->down)
			pressed = true;

		if (!down && this->down)
			released = true;
		
		this->down = down;

		if (pressed)
		{
			App->keyStateMap[vk_nokey].pressed = false;
			App->keyStateMap[vk_anykey].pressed = true;
		}

		if (released)
		{
			App->keyStateMap[vk_nokey].released = false;
			App->keyStateMap[vk_anykey].released = true;
		}
	}

	void AppHandler::HttpProgress(const HttpRequest& request, IntType received, IntType total)
	{
		if (fatalExit)
			return;
		GFX->StartOffScreenRender();
		
		Map& asyncMap = DsMap(gmlGlobal::async_load);
		asyncMap["id"] = request.id;
		asyncMap["status"] = 1;
		asyncMap["sizeDownloaded"] = received;
		asyncMap["contentLength"] = total;
		
		app_event_http(ScopeAny(global::_app->id));
	}

	void AppHandler::HttpResponse(const HttpRequest& request)
	{
		if (fatalExit)
			return;
		GFX->StartOffScreenRender();
		
		Map& asyncMap = DsMap(gmlGlobal::async_load);
		asyncMap["id"] = request.id;
		asyncMap["http_status"] = request.data->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		
		if (request.data->error())
		{
			asyncMap["status"] = -1;
			WARNING("Error fetching " + request.url + ":\n" + request.data->errorString());
		}
		else
		{
			asyncMap["status"] = 0;
			asyncMap["result"] = QString(request.data->readAll());
		}

		app_event_http(ScopeAny(global::_app->id));
	}
}

