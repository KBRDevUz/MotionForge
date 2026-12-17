#pragma once

#include "Common.hpp"
#include "Asset/Sound.hpp"

#include <QBasicTimer>
#include <QCloseEvent>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QLockFile>
#include <QLocalServer>
#include <QStringList>
#include <memory>

#define App AppHandler::handler
#define AppWin App->currentWindow
#define PR App->prRenderer
#define VB App->vbRenderer
#define IS_D3D11 (App->gfxApi == GfxApi::D3D11)
#define IS_OPENGL (App->gfxApi == GfxApi::OpenGL)

namespace MotionForge::Ui { struct DialogTheme; }
namespace CppProject
{
	struct AppEndRequest {};
	struct AppWindow;
	struct GraphicsApiHandler;
	struct Font;
	struct Object;
	struct PrimitiveRenderer;
	struct Raycast;
	struct Shader;
	struct Surface;
	struct VertexBuffer;
	struct VertexBufferRenderer;

	// Application handler
	struct AppHandler : QObject
	{
		AppHandler(int& argc, char* argv[]);
		~AppHandler();

		// Run QApplication instance.
		int Run();

		// Stop the failed session without serializing its scene or marking recovery clean.
		void HandleFatalError(const QString& error);

		// Load app assets.
		void LoadAssets();

		// Create a new AppWindow containing an GLRenderer.
		AppWindow* AddWindow(QRect rect = {}, IntType id = 0, AppWindow* from = nullptr);

		// Runs once per frame and runs the app logic and drawing to the opened widgets or headless surface.
		void timerEvent(QTimerEvent* event) override;

		// Apply UI scaling before input and drawing use the new logical window size.
		void UpdateInterfaceScale();

		// Gets the amount of milliseconds since the application started.
		IntType GetMsec() const;

		// Executes a modal QDialog, returning the result.
		MotionForge::Ui::DialogTheme EditorTheme() const;
		int ExecDialog(QDialog* dialog);

		// Sets whether a GML key is down.
		void SetKeyDown(QKeyEvent* event, BoolType down);

		// Sets whether a Windows key is down (right or left shift/alt/control).
		void SetWinKeyDown(IntType key, BoolType down);

		// Runs when a HTTP request progresses.
		struct HttpRequest;
		void HttpProgress(const HttpRequest& request, IntType received, IntType total);

		// Runs when a HTTP response is received.
		void HttpResponse(const HttpRequest& request);

		GfxApi gfxApi = DEFAULT_GFX_API;
		BoolType headless = false;
		BoolType fatalExit = false;
		BoolType eventLoopRunning = false;
		BoolType restartRequested = false;
		QString fatalError, diagnosticLogPath;
		Surface* headlessSurface = nullptr;
		PrimitiveRenderer* prRenderer = nullptr;
		VertexBufferRenderer* vbRenderer = nullptr;
		Raycast* worldRaycast = nullptr;
		
		QVector<QString> args;
        std::unique_ptr<QLockFile> launchLock;
        QLocalServer* launchServer = nullptr;
        bool duplicateLaunch = false;
        QStringList forwardedFiles;
        QString startupUpdateVersion;
        bool AcquireSingleInstance();
        void ReleaseSingleInstance();
		AppWindow* mainWindow = nullptr;
		AppWindow* mouseWindow = nullptr;
		AppWindow* currentWindow = nullptr;
		QVector<AppWindow*> windows;
		struct AddedWindow
		{
			IntType id;
			QRect rect;
			AppWindow* from = nullptr;
			BoolType maximize = false;
		};
		QVector<AddedWindow> addedWindows;
		QString messageCaption = "";

		QBasicTimer stepTimer;
		std::chrono::steady_clock::time_point stepDeadline, loadDrawDeadline;
		BoolType blocked = false;

		Timer randomizeTimer;
		IntType startTime = 0;
		RealType scale = 1.0;
		RealType requestedScale = 0.0;
		IntType fullscreenRequest = -1;
		IntType targetFps = 60;
		Timer frameTimer;
		QDateTime fpsLastUpdate;
		std::chrono::steady_clock::time_point fpsSampleStart;
		IntType fpsSampleFrames = 0;

		QNetworkAccessManager httpManager;
		IntType httpNextId = 1;
		struct HttpRequest
		{
			IntType id;
			QNetworkReply* data = nullptr;
			QString url;
		};

		AudioHandler audio;

		QVector<QThread*> threads;

		QHash<IntType, Qt::CursorShape> cursorMap;
		QHash<IntType, IntType> keyMap;

		// Keyboard key state, pressed/released is reset after each step
		struct KeyState
		{
			BoolType down = false, pressed = false, released = false;
			void SetDown(BoolType down);
		};
		QHash<IntType, KeyState> keyStateMap;
		QHash<IntType, KeyState> keyWinStateMap;

		static AppHandler* handler;
	};
}
