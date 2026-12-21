#include "Generated/Scripts.hpp"

#include "Asset/TextFile.hpp"
#include "Asset/Shader.hpp"
#include "Render/Raycast.hpp"
#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "../UI/NativeDialogTheme.hpp"
#include <QDockWidget>
#include <QShortcut>
#include <QStyleFactory>
#include <QPointer>
#include <QTimer>
#include "../Prisma/PrismaArchive.hpp"
#include "../Resource/ProjectResourcePath.hpp"
#include "../Blockbench/BlockbenchModel.hpp"
#include "../MeshImport/MeshImport.hpp"
#include "../UI/EditingDialogs.hpp"
#include "../UI/AIAssistant.hpp"
#include "../Import/VexelCompatibility.hpp"
#include "../Import/MinecraftPack.hpp"
#include "../UI/MaterialStudio.hpp"
#include "../UI/CinematicStudio.hpp"
#include "../UI/CharacterPresets.hpp"
#include "../UI/CharacterStudio.hpp"
#include "../UI/CharacterMotionStudio.hpp"
#include "../UI/RigWorkspace.hpp"
#include "../Cinematic/Terrain.hpp"
#include "../Cinematic/WeatherGeometry.hpp"
#include <QUuid>
#include <QMessageBox>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSettings>
#include <QSignalBlocker>
#include <QCoreApplication>
#include <QFileDialog>
#include <QInputDialog>
#include <QHash>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QVBoxLayout>
#include <QLabel>
#include <memory>
#define ZIP_STATIC
#include <zip.h>

#include "UI/SecondaryMotionStudio.hpp"

namespace CppProject
{
	QDirIterator* fileFindIt = nullptr;
    StringType motionforge_resource_pack_prepare(StringType filename,StringType directory)
    {
        try {
            const auto prepared=MotionForge::MinecraftPack::normalize(filename.QStr(),directory.QStr());
            if(prepared.bedrock&&!App->headless)
                QMessageBox::information(nullptr,"Bedrock resource pack","Compatible block and item textures imported. Bedrock geometry, animation, behavior and UI definitions are not converted by this adapter.");
            return prepared.path;
        }catch(const std::exception& e){return QString("Resource pack import failed: ")+QString::fromUtf8(e.what());}
    }


    void motionforge_ai_settings()
    {
        if (App->headless) return;
        MotionForge::AI::SettingsDialog dialog;
        App->ExecDialog(&dialog);
    }

    void motionforge_ai_settings_page(IntType page)
    {
        if (App->headless) return;
        MotionForge::AI::SettingsDialog dialog{int(page)};
        App->ExecDialog(&dialog);
    }

    static QPointer<QDockWidget> lumiDock;
    static QPointer<MotionForge::AI::ChatPanel> lumiPanel;
    static QPointer<QShortcut> lumiShortcut;
    static bool lumiRequested=false, lumiEditor=false, lumiRestorePending=false;
    static void lumiReleaseKeys()
    {
        for(IntType key:App->keyStateMap.keys())App->keyStateMap[key]={};
        for(IntType key:App->keyWinStateMap.keys())App->keyWinStateMap[key]={};
    }

    static void lumiTryRestoreEditorFocus()
    {
        if(!lumiRestorePending||!lumiEditor||!App->mainWindow||lumiRequested||
           (lumiDock&&lumiDock->isVisible())||!App->mainWindow->isActiveWindow()||
           QApplication::activeModalWidget())return;
        lumiRestorePending=false;
        App->mainWindow->RestoreEditorFocus();
    }

    static MotionForge::Ui::DialogTheme lumiTheme()
    {
        MotionForge::Ui::DialogTheme theme;
        theme.scale=App->scale;
        if(global::_app&&!global::_app->startup_error) {
            theme.background=GFX->IntToQColor(global::c_level_middle);
            theme.panel=GFX->IntToQColor(global::c_level_top);
            theme.input=GFX->IntToQColor(global::c_input_background);
            theme.text=MotionForge::Ui::Blend(theme.background,GFX->IntToQColor(global::c_text_main),global::a_text_main);
            theme.secondary=MotionForge::Ui::Blend(theme.background,GFX->IntToQColor(global::c_text_secondary),global::a_text_secondary);
            theme.border=MotionForge::Ui::Blend(theme.background,GFX->IntToQColor(global::c_border),global::a_border);
            theme.accent=GFX->IntToQColor(global::c_accent);
            theme.accentText=GFX->IntToQColor(global::c_button_text);
        }
        return theme;
    }

    static void lumiApplyTheme()
    {
        if(!lumiDock)return;
        const auto theme=lumiTheme();
        const auto css=MotionForge::Ui::DialogStyleSheet(theme);
        if(lumiDock->styleSheet()==css)return;
        QPalette palette=lumiDock->palette();
        palette.setColor(QPalette::Window,theme.background);
        palette.setColor(QPalette::WindowText,theme.text);
        palette.setColor(QPalette::Base,theme.input);
        palette.setColor(QPalette::Text,theme.text);
        palette.setColor(QPalette::Button,theme.panel);
        palette.setColor(QPalette::ButtonText,theme.text);
        palette.setColor(QPalette::Highlight,theme.accent);
        palette.setColor(QPalette::HighlightedText,theme.accentText);
        lumiDock->setPalette(palette);
        QFont font=QApplication::font();
        font.setPixelSize(std::max(10,int(std::round(13*theme.scale))));
        lumiDock->setFont(font);lumiDock->setStyleSheet(css);
    }

    static void lumiToggle()
    {
        if(!lumiEditor || !App->mainWindow || QApplication::activeModalWidget())return;
        if(lumiRequested || (lumiDock&&lumiDock->isVisible())) {
            lumiRequested=false;
            if(lumiDock)QTimer::singleShot(0,lumiDock.data(),[]{if(lumiDock)lumiDock->hide();});
        } else {
            lumiRestorePending=false;
            lumiRequested=true;
        }
    }

    BoolType motionforge_ai_panel_active(BoolType editor)
    {
        if(App->headless||!App->mainWindow)return false;
        lumiEditor=editor;
        if(!lumiShortcut) {
            lumiShortcut=new QShortcut(QKeySequence(Qt::CTRL|Qt::Key_L),App->mainWindow);
            QObject::connect(lumiShortcut.data(),&QShortcut::activated,App->mainWindow,[]{lumiToggle();});
        }
        if(!editor) {
            lumiRequested=false;lumiRestorePending=false;
            if(lumiDock&&lumiDock->isVisible()) {
                if(lumiPanel)lumiPanel->invalidate();
                QTimer::singleShot(0,lumiDock.data(),[]{if(lumiDock)lumiDock->hide();});
            }
            return false;
        }
        // A floating chat or modal can briefly deactivate the main window.
        // Retry on the ordinary editor tick instead of losing the restoration.
        lumiTryRestoreEditorFocus();
        return lumiRequested||(lumiDock&&lumiDock->isVisible());
    }

    // Existing editor menu opens/toggles the native dock. No nested render event loop.
    StringType motionforge_ai_chat(StringType)
    {
        lumiEditor=true;
        lumiToggle();
        return "";
    }

    StringType motionforge_ai_panel_poll(StringType scene)
    {
        if(App->headless||!App->mainWindow||!lumiEditor)return "";
        if(lumiRequested) {
            lumiRequested=false;
            if(!lumiDock) {
                auto* dock=new QDockWidget("Lumi Agentic",App->mainWindow);
                dock->setObjectName("motionforgeLumiDock");
                dock->setAllowedAreas(Qt::LeftDockWidgetArea|Qt::RightDockWidgetArea);
                dock->setFeatures(QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);
                if(auto* style=QStyleFactory::create("Fusion")) {style->setParent(dock);dock->setStyle(style);}
                lumiPanel=new MotionForge::AI::ChatPanel(scene.QStr(),dock);
                dock->setWidget(lumiPanel.data());lumiDock=dock;
                QObject::connect(qApp,&QApplication::focusChanged,dock,[dock](QWidget* old,QWidget* now){
                    const auto inside=[dock](QWidget* widget){return widget&&(widget==dock||dock->isAncestorOf(widget));};
                    if(inside(old)!=inside(now))lumiReleaseKeys();
                });
                QObject::connect(dock,&QDockWidget::visibilityChanged,dock,[](bool visible){
                    if(visible){lumiRestorePending=false;return;}
                    lumiReleaseKeys();lumiRestorePending=lumiEditor;
                    if(lumiDock)QTimer::singleShot(0,lumiDock.data(),[]{lumiTryRestoreEditorFocus();});
                });
                // Qt panel is laid out beside the renderer, not over the swapchain.
                lumiPanel->openSettings=[] {
                    if(!lumiDock||!lumiPanel)return;
                    auto* dialog=new MotionForge::AI::SettingsDialog;
                    dialog->setParent(lumiDock.data(),dialog->windowFlags());
                    dialog->setAttribute(Qt::WA_DeleteOnClose);
                    MotionForge::Ui::ApplyDialogTheme(dialog,lumiTheme());
                    QObject::connect(dialog,&QDialog::finished,lumiPanel.data(),[](int){if(lumiPanel)lumiPanel->reloadProvider();});
                    dialog->open();
                };
                QTimer::singleShot(0,dock,[dock]{
                    if(!lumiEditor)return;
                    App->mainWindow->addDockWidget(Qt::RightDockWidgetArea,dock);
                    App->mainWindow->resizeDocks({dock},{std::max(270,int(340*App->scale))},Qt::Horizontal);
                    dock->show();lumiApplyTheme();if(lumiPanel)lumiPanel->focusComposer();
                });
            } else {
                QTimer::singleShot(0,lumiDock.data(),[]{if(lumiEditor&&lumiDock){lumiDock->show();if(lumiPanel)lumiPanel->focusComposer();}});
            }
        }
        if(!lumiPanel)return "";
        lumiPanel->updateSnapshot(scene.QStr());
        QTimer::singleShot(0,lumiDock.data(),[]{lumiApplyTheme();});
        return lumiPanel->takeResult();
    }

	RealType motionforge_confirm_dialog(StringType title, StringType message, StringType save, StringType discard, StringType cancel)
	{
		if (App->headless) return 2;
		MotionForge::EditingUI::ConfirmDialog dialog(title.QStr(),message.QStr(),save.QStr(),discard.QStr(),cancel.QStr());
		App->ExecDialog(&dialog);
		return dialog.selected();
	}

    // Staged textures are copied by the ordinary project resource importer before cleanup.
    static std::unique_ptr<QTemporaryDir> materialStudioStage;
    StringType motionforge_material_studio(RealType alpha, RealType roughness, RealType metallic,
        RealType emission, RealType color, RealType mapFormat, StringType baseMap, StringType packedMap,
        StringType normalMap, BoolType texturesEnabled, BoolType colorEnabled, StringType frostPath)
    {
        if (App->headless) return "";
        materialStudioStage.reset();
        using namespace MotionForge::EditingUI;
        Material material;
        auto bounded=[](double v,double low,double high,double fallback){
            return std::isfinite(v)?std::clamp(v,low,high):fallback;
        };
        material.alpha=bounded(alpha,0.,1.,1.);
        material.roughness=bounded(roughness,0.,1.,.8);
        material.metallic=bounded(metallic,0.,1.,0.);
        material.emission=bounded(emission,0.,10000.,0.);
        material.color=int(bounded(color,0.,16777215.,16777215.));
        material.format=int(bounded(mapFormat,0.,2.,2.));
        const std::array<QString,3> paths{baseMap.QStr(),packedMap.QStr(),normalMap.QStr()};
        if(texturesEnabled)
            for(size_t i=0;i<paths.size();++i)
                if(!paths[i].isEmpty())
                {
                    material.maps[i].png=readMaterialImage(paths[i]);
                    material.maps[i].name=QFileInfo(paths[i]).fileName();
                }
        MaterialStudio dialog(std::move(material),texturesEnabled,colorEnabled,frostPath.QStr());
        if(App->ExecDialog(&dialog)!=QDialog::Accepted)return "";
        const auto result=dialog.materialResult();
        QJsonObject output{{"alpha",result.alpha},{"roughness",result.roughness},
            {"metallic",result.metallic},{"emission",result.emission},{"color",result.color},{"format",result.format}};
        const std::array<const char*,3> keys{"base","packed","normal"};
        for(size_t i=0;i<keys.size();++i)
        {
            const auto& map=result.maps[i];
            QString path;
            if(texturesEnabled&&map.changed)
            {
                if(map.useDefault)path="-";
                else if(!map.png.isEmpty())
                {
                    if(!materialStudioStage) materialStudioStage=std::make_unique<QTemporaryDir>();
                    if(!materialStudioStage->isValid())
                    {
                        materialStudioStage.reset();
                        QMessageBox warning(QMessageBox::Warning,"Material Studio","Could not stage material textures.",QMessageBox::Ok);App->ExecDialog(&warning);return "";
                    }
                    path=materialStudioStage->path()+"/mfmat_"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".png";
                    QSaveFile file(path);
                    if(!file.open(QIODevice::WriteOnly)||file.write(map.png)!=map.png.size()||!file.commit())
                    {
                        materialStudioStage.reset();
                        QMessageBox warning(QMessageBox::Warning,"Material Studio","Could not stage material textures.",QMessageBox::Ok);App->ExecDialog(&warning);return "";
                    }
                }
            }
            output.insert(QLatin1String(keys[i]),path);
        }
        return QString::fromUtf8(QJsonDocument(output).toJson(QJsonDocument::Compact));
    }

    void motionforge_material_studio_finish()
    {
        materialStudioStage.reset();
    }

	StringType motionforge_mesh_convert(StringType filename)
	{
		try
		{
			const auto workspace = QDir(projects_directory_get().QStr()).absoluteFilePath("../imports");
			const auto result = MotionForge::MeshImport::Converter().convert(filename.QStr(), workspace);
			if (!result.warnings.isEmpty() && !App->headless)
			{
				QMessageBox report(QMessageBox::Information, "MotionForge mesh import",
					"Mesh converted to editable native objects. Some source features required fallback.", QMessageBox::Ok);
				report.setDetailedText(result.warnings.join("\n"));
				App->ExecDialog(&report);
			}
			return result.path;
		}
		catch (const std::exception& error)
		{
			return QString("Mesh import failed: ") + QString::fromUtf8(error.what());
		}
	}

	StringType motionforge_blockbench_convert(StringType filename, RealType targetFps)
	{
		if (App->headless)
			return "Blockbench import failed: interactive import is unavailable in headless mode; convert the file first and load the prepared .miobject";
		try
		{
			const auto animations = MotionForge::Blockbench::animationNames(filename.QStr());
			int clip = -1;
			if (!animations.isEmpty())
			{
				QStringList choices{"Bind pose (no animation)"};
				for (int i = 0; i < animations.size(); ++i)
					choices.append(QString::number(i + 1) + ": " + animations[i]);
				QInputDialog selection;
				selection.setWindowTitle("Import Blockbench animation");
				selection.setLabelText("Choose the animation to import as editable keyframes");
				selection.setComboBoxItems(choices);
				selection.setComboBoxEditable(false);
				selection.setTextValue(choices[1]);
				if (!App->ExecDialog(&selection)) return "";
				clip = choices.indexOf(selection.textValue()) - 1;
			}
			QFileDialog destination;
			destination.setWindowTitle("Save imported Blockbench assets");
			destination.setFileMode(QFileDialog::Directory);
			destination.setOption(QFileDialog::ShowDirsOnly, true);
			if (!App->ExecDialog(&destination) || destination.selectedFiles().isEmpty()) return "";
			return MotionForge::Blockbench::convertFile(filename.QStr(), destination.selectedFiles().first(), targetFps, clip);
		}
		catch (const std::exception& error)
		{
			return QString("Blockbench import failed: ") + QString::fromUtf8(error.what());
		}
	}

	// Return a safe, actual project-relative resource name rather than opening
	// a stale absolute path or silently selecting an ambiguous filename.
	StringType motionforge_project_resource_path(StringType root, StringType reference, StringType modelBase)
	{
		try
		{
			const auto result=MotionForge::Resources::resolveProjectFile(root.ToStdString(),reference.ToStdString(),modelBase.ToStdString());
			return QString::fromUtf8(result.data(),static_cast<int>(result.size()));
		}
		catch(const std::exception&)
		{
			return "";
		}
	}


	StringType motionforge_prisma_inspect(StringType filename)
	{
		return MotionForge::Prisma::inspectFile(filename.QStr());
	}

    namespace
    {
        QString prismaWorkspaceRoot()
        {
            return QDir(projects_directory_get().QStr()).absoluteFilePath("../prism");
        }
        QString ownedPrismaWorkspace(const QString& directory)
        {
            if (directory.isEmpty()) return {};
            const QFileInfo info(QDir::cleanPath(directory));
            const auto root = QDir(prismaWorkspaceRoot()).canonicalPath();
            const auto path = info.canonicalFilePath();
            if (root.isEmpty() || path.isEmpty() || info.isSymLink() || !info.isDir() ||
                QFileInfo(path).absolutePath() != root || !info.fileName().startsWith("prism-")) return {};
            QFile marker(QDir(path).filePath(".motionforge-import-session"));
            if (QFileInfo(marker).isSymLink() || !marker.open(QIODevice::ReadOnly) ||
                marker.read(64) != QByteArray("MotionForge Prisma workspace v1\n")) return {};
            return path;
        }
    }

    StringType motionforge_prisma_workspace_root()
    {
        const auto root = prismaWorkspaceRoot();
        return QDir().mkpath(root) ? QDir(root).canonicalPath() + "/" : QString();
    }

    BoolType motionforge_prisma_is_workspace(StringType directory)
    {
        return !ownedPrismaWorkspace(directory.QStr()).isEmpty();
    }

    BoolType motionforge_prisma_discard_workspace(StringType directory)
    {
        const auto path = ownedPrismaWorkspace(directory.QStr());
        return !path.isEmpty() && QDir(path).removeRecursively();
    }

    // Promote a full imported session before saving the native project. Never
    // overwrite an existing directory or delete the only asset copy on error.
    BoolType motionforge_prisma_copy_workspace(StringType directory, StringType destination)
    {
        const auto path = ownedPrismaWorkspace(directory.QStr());
        const auto target = QDir(destination.QStr()).canonicalPath();
        if (path.isEmpty() || target.isEmpty() || target == path ||
            target.startsWith(path + "/") || QFileInfo(destination.QStr()).isSymLink() ||
            !QDir(target).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty()) return false;
        QDirIterator entries(path, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (entries.hasNext())
        {
            const auto input = entries.next();
            const auto relative = QDir(path).relativeFilePath(input);
            if (relative == ".motionforge-import-session") continue;
            const QFileInfo info(input);
            if (info.isSymLink()) return false;
            const auto output = QDir(target).filePath(relative);
            if (info.isDir())
            {
                if (!QDir().mkpath(output)) return false;
            }
            else if (!info.isFile() || !QDir().mkpath(QFileInfo(output).absolutePath()) || !QFile::copy(input, output))
                return false;
        }
        return true;
    }

	StringType motionforge_prisma_convert(StringType filename, RealType targetFps, StringType projectsDirectory)
	{
        (void)projectsDirectory;
        const QString root = motionforge_prisma_workspace_root().QStr();
        if (root.isEmpty()) return "Prisma3D conversion blocked: cannot create Projects/prism.";
		MotionForge::Prisma::AudioResolver resolver;
		if (!App->headless)
			resolver = [](const QString& reference,const QStringList& candidates) -> QString
			{
				QDialog dialog;
				dialog.setWindowTitle("Associate Prisma3D audio");
				QVBoxLayout layout(&dialog);
				QLabel label("Missing audio reference: "+reference.left(512)+"\nChoose an embedded audio file, or leave the track unassigned.");
				label.setTextFormat(Qt::PlainText);
				label.setWordWrap(true);
				layout.addWidget(&label);
				QComboBox selection;
				selection.addItem("Leave unassigned");
				selection.addItems(candidates);
				layout.addWidget(&selection);
				QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
				QObject::connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
				QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
				layout.addWidget(&buttons);
				if (!App->ExecDialog(&dialog) || selection.currentIndex() <= 0) return {};
				return candidates.at(selection.currentIndex()-1);
			};
        // Ask once for a folder containing unbundled PNGs, using Windows' native
        // directory picker. Match by exact basename; never guess ambiguous assets.
        MotionForge::Prisma::TextureResolver textureResolver;
        bool textureFolderAsked=false;
        QString textureFolder;
        if (!App->headless)
            textureResolver = [&](const QString& reference) -> QString
            {
                if (!textureFolderAsked)
                {
                    textureFolderAsked=true;
                    QFileDialog picker;
                    picker.setWindowTitle("Prisma3D: locate missing texture folder (optional)");
                    picker.setDirectory(QFileInfo(filename.QStr()).absolutePath());
                    picker.setFileMode(QFileDialog::Directory);
                    picker.setOption(QFileDialog::ShowDirsOnly,true);
                    if (App->ExecDialog(&picker) && !picker.selectedFiles().isEmpty())
                        textureFolder=QDir(picker.selectedFiles().first()).canonicalPath();
                }
                if (textureFolder.isEmpty()) return {};
                QString normalized=reference;normalized.replace('\\','/');
                const auto basename=QFileInfo(normalized).fileName();
                if (basename.isEmpty()) return {};
                QString match;int count=0;
                QDirIterator files(textureFolder,QDir::Files,QDirIterator::Subdirectories);
                while (files.hasNext() && count++<20000)
                {
                    const QFileInfo candidate(files.next());
                    if (candidate.fileName().compare(basename,Qt::CaseInsensitive)!=0) continue;
                    const auto path=candidate.canonicalFilePath();
                    if (!path.startsWith(textureFolder+"/",Qt::CaseInsensitive)) continue;
                    if (!match.isEmpty() && path!=match) return {};
                    match=path;
                }
                return files.hasNext()?QString():match;
            };
        const auto converted = MotionForge::Prisma::convertFile(filename.QStr(), root, targetFps, resolver, textureResolver);
        if (!QFileInfo(converted).isFile()) return converted;
        const auto session = QFileInfo(converted).absolutePath();
        QSaveFile marker(QDir(session).filePath(".motionforge-import-session"));
        const QByteArray identifier("MotionForge Prisma workspace v1\n");
        if (!marker.open(QIODevice::WriteOnly) || marker.write(identifier) != identifier.size() || !marker.commit())
        {
            // A session that cannot be marked is not eligible for automatic deletion.
            return "Prisma3D conversion blocked: could not mark the workspace; the extracted files remain in Projects/prism.";
        }
        return converted;
	}


    StringType motionforge_vexel_validate(StringType filename)
    {
        return MotionForge::Import::validateVexelFile(filename.QStr());
    }

    // Only catalog IDs resolve to verified originals. Never interpret model
    // output as a disk path, URL, shell command or arbitrary archive name.
    StringType motionforge_character_preset_select(StringType id)
    {
        namespace Presets=MotionForge::CharacterPresets;
        if(App->headless)return "Character Studio is unavailable in headless mode.";
        const auto* preset=Presets::find(id.QStr());
        if(!preset)return "Unknown character preset.";
        const auto archive=Presets::availableArchive(*preset);
        if(archive.isEmpty())return "The selected character preset is not installed or failed verification.";
        return MotionForge::Prisma::extractVerifiedAsset(archive,motionforge_prisma_workspace_root().QStr(),*preset);
    }

    StringType motionforge_asset_preset_kind(StringType id)
    {
        const auto* preset=MotionForge::CharacterPresets::find(id.QStr());
        return preset?preset->kind:QString();
    }

    StringType motionforge_character_preset(StringType headLabel,StringType modelLabel)
    {
        if(App->headless)return "";
        namespace Presets=MotionForge::CharacterPresets;
        using Studio=MotionForge::Ui::CharacterStudio;
        Studio::ViewState state;QString notice;
        // Native file/directory pickers run after the studio closes. No nested
        // modal pauses; the same search and selected preset are restored.
        for(;;){
            Studio dialog(Presets::rootPath(),state,notice,nullptr,headLabel.QStr(),modelLabel.QStr());
            if(!App->ExecDialog(&dialog))return "";
            state=dialog.selection();
            const auto action=dialog.action();
            if(action==Studio::Action::InstallFiles||action==Studio::Action::InstallFolder){
                QFileDialog browser;
                browser.setDirectory(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
                if(action==Studio::Action::InstallFolder){
                    browser.setWindowTitle("Find original asset archives in folder");
                    browser.setFileMode(QFileDialog::Directory);browser.setOption(QFileDialog::ShowDirsOnly,true);
                }else{
                    browser.setWindowTitle("Install original asset archives");
                    browser.setFileMode(QFileDialog::ExistingFiles);browser.setNameFilter("Verified original asset archives (*.zip *.rar)");
                }
                if(!App->ExecDialog(&browser)||browser.selectedFiles().isEmpty())continue;
                const auto result=action==Studio::Action::InstallFolder?
                    Presets::installFolder(browser.selectedFiles().first()):Presets::install(browser.selectedFiles());
                notice=result.installed.isEmpty()?QString():QString("Verified and installed: ")+result.installed.join(", ");
                if(!result.errors.isEmpty())notice+=(notice.isEmpty()?QString():QString("\n"))+result.errors.join("\n");
                continue;
            }
            if(action!=Studio::Action::Add)return "";
            const auto* preset=Presets::find(state.selectedId);
            if(!preset||Presets::availableArchive(*preset).isEmpty()){
                notice="The selected archive is no longer available. Reinstall and verify it.";continue;
            }
            return QString::fromUtf8(QJsonDocument(QJsonObject{{"preset",preset->id},{"attach",preset->kind=="clip"?!modelLabel.QStr().isEmpty():(preset->attachable&&state.attachToHead&&!headLabel.QStr().isEmpty())}}).toJson(QJsonDocument::Compact));
        }
    }

    StringType motionforge_character_motion(StringType preset,StringType target,StringType label,RealType tempo)
    {
        if(App->headless)return "";
        MotionForge::Ui::CharacterMotionStudio dialog(preset.QStr(),target.QStr(),label.QStr(),tempo);
        if(!App->ExecDialog(&dialog))return "";
        const auto result=dialog.resultCommand();
        return result.isEmpty()?QString():QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Compact));
    }

    StringType motionforge_character_motion_plan(StringType preset,StringType target,StringType clip,RealType frames,RealType strength,RealType slot)
    {
        QJsonObject command{{"target",target.QStr()},{"clip",clip.QStr()},{"frames",double(frames)},{"strength",double(strength)}};
        if(slot!=-1)command.insert("slot",double(slot));
        return QString::fromUtf8(QJsonDocument(MotionForge::CharacterMotion::jsonPlan(preset.QStr(),command)).toJson(QJsonDocument::Compact));
    }

    StringType motionforge_missing_asset(StringType json)
    {
        if(App->headless)return "";
        const auto entries=QJsonDocument::fromJson(json.QStr().toUtf8()).array();
        QDialog dialog;dialog.setWindowTitle("Missing Assets Manager");dialog.resize(620,390);
        auto* layout=new QVBoxLayout(&dialog);
        auto* label=new QLabel(entries.isEmpty()?"No unresolved project file references found.":"Select a missing resource to locate its original file.",&dialog);
        label->setWordWrap(true);layout->addWidget(label);
        auto* search=new QLineEdit(&dialog);search->setPlaceholderText("Find original path…");layout->addWidget(search);
        auto* list=new QListWidget(&dialog);layout->addWidget(list,1);
        for(const auto& value:entries){
            const auto entry=value.toObject();auto* item=new QListWidgetItem(entry.value("path").toString(),list);
            item->setData(Qt::UserRole,entry.value("id").toString());item->setToolTip(item->text());
        }
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,&dialog);
        auto* relink=buttons->addButton("Relink selected",QDialogButtonBox::AcceptRole);relink->setEnabled(false);layout->addWidget(buttons);
        QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        QObject::connect(list,&QListWidget::currentItemChanged,&dialog,[=](QListWidgetItem* current,QListWidgetItem*){relink->setEnabled(current&&!current->isHidden());});
        QObject::connect(search,&QLineEdit::textChanged,&dialog,[=](const QString& filter){
            for(int i=0;i<list->count();++i){auto* item=list->item(i);item->setHidden(!item->text().contains(filter,Qt::CaseInsensitive));}
            auto* current=list->currentItem();relink->setEnabled(current&&!current->isHidden());
        });
        if(list->count())list->setCurrentRow(0);
        return App->ExecDialog(&dialog)&&list->currentItem()&&!list->currentItem()->isHidden()?list->currentItem()->data(Qt::UserRole).toString():QString();
    }

    RealType motionforge_weather_hit(IntType view, RealType x, RealType y, RealType z,
        RealType dx, RealType dy, RealType dz, RealType distance, RealType radius)
    {
        if(!App->worldRaycast||distance<=0)return -1;
        const VecType direction(dx,dy,dz);
        return MotionForge::Cinematic::SweptFootprint(x,y,std::max(0.0,double(radius)),distance,[&](double px,double py){
            const auto hit=App->worldRaycast->Cast(view,VecType(px,py,z),direction,distance,false,false,true);
            return hit.found?double(hit.distance):-1.0;
        });
    }

    ArrType motionforge_weather_contact(IntType view, RealType x, RealType y, RealType z,
        RealType dx, RealType dy, RealType dz, RealType distance, RealType radius)
    {
        ArrType result;
        if(!App->worldRaycast||distance<=0)return result;
        const VecType direction(dx,dy,dz);
        const auto hit=MotionForge::Cinematic::SweptContact(x,y,std::max(0.0,double(radius)),distance,[&](double px,double py){
            const auto contact=App->worldRaycast->Cast(view,VecType(px,py,z),direction,distance,false,false,true);
            return contact.found?MotionForge::Cinematic::FlightContact{double(contact.distance),double(contact.normal.x),double(contact.normal.y),double(contact.normal.z)}:
                MotionForge::Cinematic::FlightContact{};
        });
        if(hit.distance>=0){
            result.Append(RealType(hit.distance));result.Append(RealType(hit.normalX));
            result.Append(RealType(hit.normalY));result.Append(RealType(hit.normalZ));
        }
        return result;
    }

    RealType motionforge_weather_surface(IntType view,RealType x,RealType y,RealType z,RealType radius,RealType span)
    {
        if(!App->worldRaycast)return MotionForge::Cinematic::NoSurface;
        return MotionForge::Cinematic::ExposedSnowPatch(x,y,z,radius,span,[&](double px,double py){
            const auto hit=App->worldRaycast->Cast(view,VecType(px,py,z),VecType(0,0,-1),span,false,false,true);
            return hit.found?MotionForge::Cinematic::SurfaceContact{double(hit.distance),double(hit.normal.z)}:MotionForge::Cinematic::SurfaceContact{};
        });
    }

    ArrType motionforge_weather_cover(IntType view,RealType x,RealType y,RealType z,RealType radius,RealType span,BoolType ground,RealType groundHeight)
    {
        ArrType result;
        if(!App->worldRaycast)return result;
        const auto patch=MotionForge::Cinematic::ExposedCoverPatch(x,y,z,radius,span,[&](double px,double py){
            const auto hit=App->worldRaycast->Cast(view,VecType(px,py,z),VecType(0,0,-1),span,false,false,true);
            if(hit.found)return MotionForge::Cinematic::SurfaceContact{double(hit.distance),double(hit.normal.z)};
            if(ground&&z>=groundHeight&&z-groundHeight<=span)return MotionForge::Cinematic::SurfaceContact{double(z-groundHeight),1.};
            return MotionForge::Cinematic::SurfaceContact{};
        });
        if(patch.supported)for(auto height:patch.heights)result.Append(RealType(height));
        return result;
    }

    StringType motionforge_rig_workspace(StringType snapshot)
    {
        if(App->headless||snapshot.QStr().size()>4*1024*1024)return "";
        const auto doc=QJsonDocument::fromJson(snapshot.QStr().toUtf8());
        if(!doc.isObject())return "";
        MotionForge::Ui::RigWorkspace dialog(doc.object());
        return App->ExecDialog(&dialog)?dialog.result():QString();
    }

    StringType motionforge_studio_panel(StringType mode,StringType snapshot)
    {
        if(App->headless||snapshot.QStr().size()>4*1024*1024)return "";
        const auto doc=QJsonDocument::fromJson(snapshot.QStr().toUtf8());
        if(!doc.isObject())return "";
        const QStringList modes={"director","audio","assets","world","atmosphere","render","layout","inspect","locomotion"};
        if(!modes.contains(mode.QStr()))return "";
        MotionForge::Ui::CinematicStudio dialog(mode.QStr(),doc.object());
        return App->ExecDialog(&dialog)?dialog.result():QString();
    }

    StringType motionforge_studio_layout(StringType json)
    {
        const QString root=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if(root.isEmpty()||!QDir().mkpath(root))return "";
        QSettings settings(QDir(root).filePath("CinematicWorkspace.ini"),QSettings::IniFormat);
        if(json.QStr().isEmpty())return settings.value("CustomLayout").toString();
        const auto doc=QJsonDocument::fromJson(json.QStr().toUtf8());
        if(!doc.isObject())return "";
        const auto data=doc.object();
        const auto valid=[&](const char* key,int low,int high){
            auto v=data.value(QLatin1String(key));return v.isDouble()&&v.toDouble()>=low&&v.toDouble()<=high;
        };
        if(!valid("left",160,600)||!valid("right",160,650)||!valid("bottom",90,600)||!valid("focus",0,5))return "";
        settings.setValue("CustomLayout",QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
        settings.sync();
        return settings.status()==QSettings::NoError?QString("saved"):QString();
    }

    StringType motionforge_generate_terrain(IntType width,IntType depth,IntType amplitude,IntType seed,IntType style)
    {
        try{
            const auto terrain=MotionForge::Cinematic::GenerateTerrain({int(width),int(depth),int(amplitude),std::uint32_t(seed),MotionForge::Cinematic::WorldStyle(style)});
            const auto bytes=MotionForge::Cinematic::Gzip(MotionForge::Cinematic::Schematic(terrain));
            const auto appRoot=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            if(appRoot.isEmpty())return "ERROR: Local application data directory unavailable.";
            const auto root=QDir(appRoot).filePath("GeneratedWorlds");
            if(!QDir().mkpath(root))return "ERROR: Cannot create generated worlds directory.";
            // A unique original is retained for the normal import Undo/Redo path.
            const auto path=QDir(root).filePath(QString("World-%1-%2.schem").arg(seed).arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
            QSaveFile file(path);
            if(!file.open(QIODevice::WriteOnly)||file.write(reinterpret_cast<const char*>(bytes.data()),qint64(bytes.size()))!=qint64(bytes.size())||!file.commit())
                return "ERROR: Cannot save generated schematic.";
            return path;
        }catch(const std::exception& e){return QString("ERROR: ")+QString::fromUtf8(e.what());}
    }

    StringType motionforge_secondary_setup(StringType names,BoolType ground)
    {
        if(App->headless||names.QStr().size()>131072)return "";
        const auto document=QJsonDocument::fromJson(names.QStr().toUtf8());
        const auto values=document.array();
        if(!document.isArray()||values.size()<2||values.size()>128)return "";
        QStringList tracks;
        for(const auto value:values){if(!value.isString())return "";tracks.append(value.toString().left(256));}
        MotionForge::Ui::SecondaryMotionStudio dialog(tracks,ground);
        return App->ExecDialog(&dialog)==QDialog::Accepted?dialog.config():QString();
    }

    StringType motionforge_secondary_bake(StringType request)
    {
        return MotionForge::SecondaryMotion::bakeTrackJson(request.QStr());
    }

    IntType motionforge_mesh_motion_pick(StringType labels,BoolType reset)
    {
        if(App->headless||labels.QStr().size()>524288)return -1;
        const auto doc=QJsonDocument::fromJson(labels.QStr().toUtf8());
        if(!doc.isArray()||doc.array().isEmpty()||doc.array().size()>512)return -1;
        QStringList names;
        for(const auto value:doc.array()){
            if(!value.isString())return -1;
            names.append(QString::number(names.size()+1)+". "+value.toString().left(256));
        }
        bool ok=false;
        const auto selected=QInputDialog::getItem(nullptr,reset?"Remove mesh simulation":"Select mesh to simulate",
            "Mesh instance",names,0,false,&ok);
        return ok?names.indexOf(selected):-1;
    }

    IntType motionforge_weight_pick(StringType labels,BoolType reset)
    {
        if(App->headless||labels.QStr().size()>524288)return -1;
        const auto doc=QJsonDocument::fromJson(labels.QStr().toUtf8());
        if(!doc.isArray()||doc.array().isEmpty()||doc.array().size()>512)return -1;
        const auto source=doc.array();
        QDialog dialog;dialog.setWindowTitle(reset?"Reset saved skin weights":"Choose a skinned mesh");
        dialog.resize(540,380);
        auto* layout=new QVBoxLayout(&dialog);
        auto* caption=new QLabel(reset?"Discard the selected override and restore the original imported weights. This can be undone.":"Select a mesh instance to edit its vertex weights.",&dialog);
        caption->setWordWrap(true);layout->addWidget(caption);
        auto* query=new QLineEdit(&dialog);query->setPlaceholderText("Search meshes…");query->setAccessibleName("Search meshes");layout->addWidget(query);
        auto* list=new QListWidget(&dialog);list->setAccessibleName("Skinned meshes");layout->addWidget(list,1);
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,&dialog);
        auto* ok=buttons->addButton(reset?"Reset selected mesh":"Open workspace",QDialogButtonBox::AcceptRole);
        layout->addWidget(buttons);
        int result=-1;
        const auto refresh=[&]{
            list->clear();
            for(int i=0;i<source.size();++i)
            {
                const auto name=source[i].toString().left(512);
                if(name.isEmpty()||!name.contains(query->text(),Qt::CaseInsensitive))continue;
                auto* item=new QListWidgetItem(name,list);item->setData(Qt::UserRole,i);
            }
            if(list->count()>0)list->setCurrentRow(0);
            ok->setEnabled(list->currentItem()!=nullptr);
        };
        const auto choose=[&]{
            if(const auto* item=list->currentItem()){result=item->data(Qt::UserRole).toInt();dialog.accept();}
        };
        QObject::connect(query,&QLineEdit::textChanged,&dialog,[&](const QString&){refresh();});
        QObject::connect(list,&QListWidget::currentRowChanged,&dialog,[&](int row){ok->setEnabled(row>=0);});
        QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,choose);
        QObject::connect(list,&QListWidget::itemActivated,&dialog,[&](QListWidgetItem*){if(!reset)choose();});
        QObject::connect(query,&QLineEdit::returnPressed,&dialog,[&]{if(!reset)choose();});
        refresh();query->setFocus();
        return App->ExecDialog(&dialog)==QDialog::Accepted?result:-1;
    }

    StringType motionforge_command_palette(BoolType selected,BoolType walk,BoolType run,BoolType camera,BoolType weightPaint,BoolType secondaryMotion,BoolType characterMotion)
    {
        if(App->headless)return "";
        QDialog dialog;dialog.setWindowTitle("MotionForge Command Palette");
        dialog.resize(550,390);
        auto* layout=new QVBoxLayout(&dialog);
        auto* query=new QLineEdit(&dialog);
        query->setPlaceholderText("Search actions, animation, lighting, assets…");
        query->setAccessibleName("Search commands");
        layout->addWidget(query);
        auto* list=new QListWidget(&dialog);list->setAccessibleName("Available commands");layout->addWidget(list,1);
        struct Command{QString id,label,keywords;};
        QList<Command> commands={
            {"save","Save project","file project save"},{"save-as","Save project as","file copy"},
            {"import","Import asset / character rig","asset manager zip model texture face"},
            {"undo","Undo last change","edit history"},{"redo","Redo last change","edit history"},
            {"play","Play or pause timeline","animation preview playback"},{"marker","Add timeline marker","cinematic director scene shot"},
            {"settings","Open settings","workspace preferences"},{"properties","Show inspector and environment","lighting atmosphere weather smart inspector"},
            {"weather","Open Dynamic Weather / Environment","snow rain fog wind atmosphere"},
            {"frozen-glass","Create Frozen Glass camera effect","frost frozen window ice crystal overlay camera weather"},
            {"animation-workspace","Animation workspace layout","timeline inspector layout"},
            {"lighting-workspace","Lighting workspace layout","render atmosphere layout"},
            {"missing-assets","Missing Assets Manager","relink texture model audio file asset"},
            {"character","Character Studio — facial rigs and ears","face model lapis masculine feminine cat ear character"},
            {"timeline","Show timeline","animation workspace"},{"lumi","Open Lumi Agentic","ai chat"},
            {"world","World Studio — generate and import terrain","world scenery terrain structures forest snow"},
            {"audio","Audio Studio — scene mixer","audio sound music track trim pitch volume"},
            {"render","Render Studio — output and range","render lighting shadows resolution quality"},
            {"asset-workspace","Asset workspace layout","library resources assets"},
            {"studios","Cinematic Workspace — all studios","workspace director audio world render"},
            {"assets","Asset Manager — project inventory","asset textures missing relink"},
            {"director","Cinematic Director — shot list and camera cuts","marker cinematography camera timeline"},
            {"atmosphere","Atmosphere and Lighting Studio","sun fog light weather"},
            {"layout","Workspace Layout — customize panels","dock workspace save restore"},
            {"inspect","Smart Inspector — scene tracks","scene search properties"},
            {"locomotion","Auto Walk / Run — root motion","walk run gait animate"},
            {"audio-workspace","Audio workspace layout","audio timeline editing"},
            {"export-image","Export image","render studio png"},{"export-movie","Export movie","render studio audio video mp4"}
        };
        if(characterMotion)commands.append({"character-motion","Character Motion — animate face and ears","blink eyes gaze mouth cat ears twitch expression"});
        if(selected)commands.append({"rigging","Bone Editor — skeleton and IK/FK","rig bone joint skeleton ik fk constraints pose"});
        if(selected)commands.append({"animation","Animation Library — browse and insert clips","animation library miframes"});
        if(secondaryMotion)commands.append({"secondary-motion","Secondary Motion — bake chain, hair or cloth tracks","physics gravity wind damping cloth chain hair simulation bake"});
        if(weightPaint)commands.append({"weight-paint","Weight Painting — skinned mesh","skin weights brush deformation skeleton automatic normalize mirror"});
        if(camera)commands.append({"camera","Cinematic Director — camera shot controls","dolly orbit crane lens path camera"});
        if(walk)commands.append({"walk","Insert walk cycle at playhead","animation auto walk"});
        if(run)commands.append({"run","Insert run cycle at playhead","animation auto run"});
        QString result;
        const auto refresh=[&]{
            list->clear();
            const auto search=query->text().trimmed();
            for(const auto& cmd:commands){
                const QString haystack=cmd.label+" "+cmd.keywords;
                bool matches=true;
                for(const auto& term:search.split(QLatin1Char(' '),QString::SkipEmptyParts))
                    if(!haystack.contains(term,Qt::CaseInsensitive)){matches=false;break;}
                if(!matches)continue;
                auto* item=new QListWidgetItem(cmd.label,list);item->setData(Qt::UserRole,cmd.id);
            }
            if(list->count())list->setCurrentRow(0);
        };
        const auto choose=[&]{
            if(auto* item=list->currentItem()){result=item->data(Qt::UserRole).toString();dialog.accept();}
        };
        QObject::connect(query,&QLineEdit::textChanged,&dialog,[&](const QString&){refresh();});
        QObject::connect(query,&QLineEdit::returnPressed,&dialog,choose);
        QObject::connect(list,&QListWidget::itemActivated,&dialog,[&](QListWidgetItem*){choose();});
        refresh();query->setFocus();
        if(!App->ExecDialog(&dialog))return "";
        return result;
    }

    // Store references instead of copying clips: model/resource-relative links
    // retain their original directory. Removing a library entry never deletes
    // a user file. The native editor reads the returned original .miframes.
    StringType motionforge_animation_library(StringType builtinDirectory)
    {
        if(App->headless)return "";
        const auto root=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if(root.isEmpty()||!QDir().mkpath(root)){
            QMessageBox::warning(nullptr,"Animation Library","Cannot create the local animation library directory.");
            return "";
        }
        QSettings settings(QDir(root).filePath("AnimationLibrary.ini"),QSettings::IniFormat);
        const QString key="References";
        QStringList user=settings.value(key).toStringList();
        QDialog dialog;dialog.setWindowTitle("MotionForge Animation Library");dialog.resize(720,470);
        auto* layout=new QVBoxLayout(&dialog);
        auto* caption=new QLabel("Choose a compatible animation clip. It will be inserted on the selected track at the playhead.",&dialog);
        caption->setWordWrap(true);layout->addWidget(caption);
        auto* query=new QLineEdit(&dialog);query->setPlaceholderText("Search animation clips…");layout->addWidget(query);
        auto* list=new QListWidget(&dialog);list->setAccessibleName("Animation clips");layout->addWidget(list,1);
        auto* details=new QLabel(&dialog);details->setWordWrap(true);layout->addWidget(details);
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,&dialog);
        auto* add=buttons->addButton("Add clips…",QDialogButtonBox::ActionRole);
        auto* remove=buttons->addButton("Remove reference",QDialogButtonBox::ActionRole);
        auto* insert=buttons->addButton("Insert clip",QDialogButtonBox::AcceptRole);
        layout->addWidget(buttons);
        QStringList builtin;
        QDirIterator it(builtinDirectory.QStr(),{"*.miframes"},QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
        while(it.hasNext()&&builtin.size()<2000)builtin.append(QFileInfo(it.next()).absoluteFilePath());
        builtin.sort(Qt::CaseInsensitive);
        // Validate the same JSON header and keyframe array required by the
        // project loader. Avoid presenting unsupported files as valid clips.
        const auto readClip=[](const QString& path)->QJsonObject{
            QFileInfo info(path);
            if(!info.isFile()||info.size()<=0||info.size()>32LL*1024*1024)return {};
            QFile file(path);if(!file.open(QIODevice::ReadOnly))return {};
            QJsonParseError error;
            const auto doc=QJsonDocument::fromJson(file.readAll(),&error);
            if(error.error!=QJsonParseError::NoError||!doc.isObject())return {};
            const auto o=doc.object();
            if(!o.value("format").isDouble()||!o.value("keyframes").isArray()||
               o.value("keyframes").toArray().isEmpty()||o.value("tempo").toDouble(1)<=0||
               o.value("length").toDouble()<0)return {};
            for(const auto& keyframe:o.value("keyframes").toArray()){
                const auto frame=keyframe.toObject().value("position");
                if(!frame.isDouble()||frame.toDouble()<0||frame.toDouble()>10000000)return {};
            }
            return o;
        };
        // The same verified built-in clip catalog used by Character Studio.
        // Keep the preset ID separate from ordinary user file paths.
        QMap<QString,QJsonObject> verifiedClips;
        for(const auto& value:MotionForge::CharacterPresets::catalog()){
            const auto row=value.toObject();
            if(row.value("kind")=="clip")verifiedClips.insert(row.value("id").toString(),row);
        }
        QString result;
        const auto updateDetails=[&]{
            auto* item=list->currentItem();
            const auto presetId=item?item->data(Qt::UserRole+1).toString():QString();
            if(!presetId.isEmpty()){
                const auto row=verifiedClips.value(presetId);
                const bool ready=row.value("installed").toBool();
                insert->setEnabled(ready);remove->setEnabled(false);
                details->setText(row.value("name").toString()+" · "+row.value("credit").toString()+"\n"+
                    row.value("controlHints").toString()+"\n"+(ready?"Select exactly one compatible model root and an empty timeline interval.":"Bundle unavailable — repair MotionForge installation."));
                return;
            }
            const QString path=item?item->data(Qt::UserRole).toString():QString();
            const auto clip=path.isEmpty()?QJsonObject():readClip(path);
            insert->setEnabled(!clip.isEmpty());
            remove->setEnabled(item&&user.contains(path));
            details->setText(!item?"Select a clip.":clip.isEmpty()?
                QString("Unavailable or invalid clip: %1").arg(path):
                QString("%1  •  %2 keyframes  •  %3 timeline units  •  %4").arg(QFileInfo(path).fileName())
                    .arg(clip.value("keyframes").toArray().size()).arg(clip.value("length").toDouble())
                    .arg((clip.value("is_model").toBool()||clip.value("is_model").toInt()!=0)?"Model parts":"Single track"));
        };
        const auto refresh=[&]{
            const QSignalBlocker blocker(list);
            list->clear();
            for(auto it=verifiedClips.constBegin();it!=verifiedClips.constEnd();++it){
                const auto row=it.value();const auto name=row.value("name").toString();
                if(!name.contains(query->text(),Qt::CaseInsensitive)&&!it.key().contains(query->text(),Qt::CaseInsensitive))continue;
                auto* item=new QListWidgetItem(name+(row.value("installed").toBool()?"   · Built-in verified":"   · Unavailable"),list);
                item->setData(Qt::UserRole+1,it.key());
                item->setToolTip(row.value("credit").toString());
            }
            QStringList paths=builtin;for(const auto& p:user)if(!paths.contains(p))paths.append(p);
            for(const auto& p:paths){
                const QString name=QFileInfo(p).completeBaseName();
                if(!name.contains(query->text(),Qt::CaseInsensitive)&&!p.contains(query->text(),Qt::CaseInsensitive))continue;
                auto* item=new QListWidgetItem(name+(user.contains(p)?"   · My clip":"   · Built-in"),list);
                item->setData(Qt::UserRole,p);item->setToolTip(p);
            }
            if(list->count())list->setCurrentRow(0);
            updateDetails();
        };
        QObject::connect(list,&QListWidget::currentItemChanged,&dialog,[&](QListWidgetItem*,QListWidgetItem*){updateDetails();});
        QObject::connect(query,&QLineEdit::textChanged,&dialog,[&](const QString&){refresh();});
        QObject::connect(add,&QPushButton::clicked,&dialog,[&]{
            const auto paths=QFileDialog::getOpenFileNames(&dialog,"Add animation clips",QString(),"Animation clips (*.miframes)");
            QStringList invalid;
            for(const auto& p:paths){
                if(readClip(p).isEmpty()){invalid.append(QFileInfo(p).fileName());continue;}
                const QString absolute=QFileInfo(p).absoluteFilePath();
                if(!user.contains(absolute)&&user.size()<2000)user.append(absolute);
            }
            settings.setValue(key,user);settings.sync();refresh();
            if(!invalid.isEmpty())QMessageBox::warning(&dialog,"Invalid animation clips",invalid.join("\n"));
        });
        QObject::connect(remove,&QPushButton::clicked,&dialog,[&]{
            if(auto* item=list->currentItem()){user.removeAll(item->data(Qt::UserRole).toString());settings.setValue(key,user);settings.sync();refresh();}
        });
        QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        const auto choose=[&]{
            if(!insert->isEnabled()||!list->currentItem())return;
            const auto id=list->currentItem()->data(Qt::UserRole+1).toString();
            result=id.isEmpty()?list->currentItem()->data(Qt::UserRole).toString():QString("mf-preset:")+id;
            dialog.accept();
        };
        QObject::connect(insert,&QPushButton::clicked,&dialog,choose);
        QObject::connect(list,&QListWidget::itemActivated,&dialog,[&](QListWidgetItem*){choose();});
        refresh();return App->ExecDialog(&dialog)?result:QString();
    }

    StringType motionforge_mine_archive(StringType filename)
    {
        MotionForge::Prisma::MineArchivePicker picker;
        if (!App->headless) {
            picker=[](const QStringList& choices)->QString{
                QInputDialog dialog;
                dialog.setWindowTitle("Choose template or character rig");
                dialog.setLabelText("Select the original object/project to import. Associated textures and models stay together.");
                dialog.setComboBoxItems(choices);
                dialog.setComboBoxEditable(false);
                dialog.setTextValue(choices.first());
                return App->ExecDialog(&dialog) ? dialog.textValue() : QString();
            };
        }
        return MotionForge::Prisma::extractMineArchive(filename.QStr(),motionforge_prisma_workspace_root().QStr(),picker);
    }


	StringType motionforge_shader_import()
	{
		// An imported pair overrides only a known MotionForge shader; never
		// execute arbitrary script files or modify the shipped shader resources.
		QFileDialog dialog;
		dialog.setModal(true);
		dialog.setWindowTitle("Import shader pair or shader-pack ZIP");
		dialog.setFileMode(QFileDialog::ExistingFile);
		dialog.setNameFilters({"Shader sources and shader packs (*.vsh *.fsh *.zip)"});
		if (!App->ExecDialog(&dialog) || dialog.selectedFiles().isEmpty())
			return "";

		const QFileInfo chosen(dialog.selectedFiles().first());
		const QRegularExpression safeName("^[A-Za-z_][A-Za-z_0-9]{0,79}$");
		QString name;
		Shader* target = nullptr;
		QByteArray vs, fs;
		const auto readSource = [](const QString& filename) -> QByteArray
		{
			QFileInfo info(filename);
			if (!info.isFile() || info.isSymLink() || info.size() <= 0 || info.size() > 1024 * 1024)
				return {};
			QFile file(filename);
			return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
		};

		if (chosen.suffix().compare("zip", Qt::CaseInsensitive) == 0)
		{
			if (!chosen.isFile() || chosen.isSymLink() || chosen.size() > 512LL * 1024 * 1024)
				return "Invalid shader pack ZIP (maximum 512 MiB).";
			int zipError = 0;
			std::unique_ptr<zip_t, decltype(&zip_discard)> archive(zip_open(chosen.absoluteFilePath().toUtf8().constData(), ZIP_RDONLY, &zipError), zip_discard);
			if (!archive) return "Cannot read shader pack ZIP.";
			const auto count = zip_get_num_entries(archive.get(), 0);
			if (count < 0 || count > 20000) return "Too many entries in shader pack.";
			QHash<QString, zip_uint64_t> entries;
			bool minecraftPass = false;
			for (zip_int64_t i = 0; i < count; ++i)
			{
				zip_stat_t stat;
				zip_stat_init(&stat);
				if (zip_stat_index(archive.get(), i, 0, &stat) != 0 || !(stat.valid & ZIP_STAT_NAME) || !(stat.valid & ZIP_STAT_SIZE))
					return "Invalid shader pack entry.";
				const QString entry = QString::fromUtf8(stat.name);
				if (entry.startsWith("shaders/gbuffers_") || entry.startsWith("shaders/composite") || entry == "shaders/final.fsh" || entry == "shaders/shaders.properties")
					minecraftPass = true;
				if (!entry.startsWith("shaders/") || stat.size == 0 || stat.size > 1024 * 1024) continue;
				if (entries.contains(entry)) return "Duplicate shader pack entry.";
				entries.insert(entry, i);
			}
			QStringList names, prefixes;
			QList<Shader*> targets;
			for (Shader* shader : Shader::allShaders)
			{
				if (!shader || !safeName.match(shader->name).hasMatch() || shader->name.startsWith("common_")) continue;
				for (const QString& directory : {QString("shaders/motionforge/"), QString("shaders/")})
				{
					const QString prefix = directory + shader->name;
					if (entries.contains(prefix + ".vsh") && entries.contains(prefix + ".fsh"))
					{
						names.append(shader->name);
						prefixes.append(prefix);
						targets.append(shader);
						break;
					}
				}
			}
			if (names.isEmpty()) return minecraftPass ?
				"Minecraft OptiFine/Iris shader pack detected. Its gbuffers/composite/final pass ABI is not compatible with MotionForge yet. An adapted registered MotionForge shader pair in shaders/motionforge/ is required." :
				"No compatible registered MotionForge shader pairs were found in shaders/ or shaders/motionforge/.";
			QDialog selection;
			selection.setWindowTitle("Choose compatible shader-pack pass");
			auto* layout = new QVBoxLayout(&selection);
			auto* label = new QLabel("Only adapted MotionForge passes are supported. Minecraft-specific passes are not installed.", &selection);
			label->setWordWrap(true);
			layout->addWidget(label);
			auto* combo = new QComboBox(&selection);
			combo->addItems(names);
			layout->addWidget(combo);
			auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &selection);
			QObject::connect(buttons, &QDialogButtonBox::accepted, &selection, &QDialog::accept);
			QObject::connect(buttons, &QDialogButtonBox::rejected, &selection, &QDialog::reject);
			layout->addWidget(buttons);
			if (App->ExecDialog(&selection) != QDialog::Accepted) return "";
			const int selected = combo->currentIndex();
			name = names[selected];
			target = targets[selected];
			const auto readEntry = [&](const QString& entry) -> QByteArray {
				const auto index = entries.value(entry);
				zip_stat_t stat;
				zip_stat_init(&stat);
				if (zip_stat_index(archive.get(), index, 0, &stat) != 0 || stat.size == 0 || stat.size > 1024 * 1024) return {};
				std::unique_ptr<zip_file_t, decltype(&zip_fclose)> file(zip_fopen_index(archive.get(), index, 0), zip_fclose);
				if (!file) return {};
				QByteArray result(int(stat.size), '\0');
				zip_int64_t offset = 0;
				while (offset < zip_int64_t(stat.size)) {
					const auto read = zip_fread(file.get(), result.data() + offset, stat.size - offset);
					if (read <= 0) return {};
					offset += read;
				}
				return result;
			};
			vs = readEntry(prefixes[selected] + ".vsh");
			fs = readEntry(prefixes[selected] + ".fsh");
		}
		else
		{
			name = chosen.completeBaseName();
			if (!safeName.match(name).hasMatch())
				return "Invalid shader name. Only letters, numbers and underscores are allowed.";
			for (Shader* shader : Shader::allShaders)
				if (shader && shader->name == name) { target = shader; break; }
			if (!target)
				return "This shader name is not registered by MotionForge. Select an adapted .vsh/.fsh pair.";
			vs = readSource(chosen.dir().filePath(name + ".vsh"));
			fs = readSource(chosen.dir().filePath(name + ".fsh"));
		}
		if (vs.isEmpty() || fs.isEmpty())
			return "A shader needs two readable stages with the same name: .vsh and .fsh (up to 1 MiB each).";

		const QString root = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("Shaders");
		if (!QDir().mkpath(root))
			return "Cannot create the user shader directory.";
		const QString destinationVs = QDir(root).filePath(name + ".vsh");
		const QString destinationFs = QDir(root).filePath(name + ".fsh");
		if (QFileInfo(destinationVs).isSymLink() || QFileInfo(destinationFs).isSymLink())
			return "Linked shader files cannot be replaced.";

		const bool oldVs = QFileInfo::exists(destinationVs);
		const bool oldFs = QFileInfo::exists(destinationFs);
		const QByteArray backupVs = oldVs ? readSource(destinationVs) : QByteArray{};
		const QByteArray backupFs = oldFs ? readSource(destinationFs) : QByteArray{};
		if ((oldVs && backupVs.isEmpty()) || (oldFs && backupFs.isEmpty()))
			return "Existing shader overrides cannot be backed up safely.";
		const auto writeStage = [](const QString& filename, const QByteArray& data) -> bool
		{
			QSaveFile file(filename);
			file.setDirectWriteFallback(false);
			return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
		};
		const auto rollback = [&]
		{
			if (oldVs) writeStage(destinationVs, backupVs);
			else QFile::remove(destinationVs);
			if (oldFs) writeStage(destinationFs, backupFs);
			else QFile::remove(destinationFs);
		};

		if (!writeStage(destinationVs, vs) || !writeStage(destinationFs, fs))
		{
			rollback();
			return "Cannot save the shader sources. Previous shaders were restored.";
		}
		target->Load(false);
		if (!target->IsLoaded())
		{
			rollback();
			target->Load(false);
			return "Shader compilation failed. The original shader has been restored.";
		}
		return "OK";
	}

	StringType motionforge_prisma_extract(StringType filename)
	{
		QFileDialog dialog;
		dialog.setWindowTitle("Extract Prisma3D files");
		dialog.setFileMode(QFileDialog::Directory);
		dialog.setOption(QFileDialog::ShowDirsOnly, true);
		if (App->ExecDialog(&dialog) != QDialog::Accepted || dialog.selectedFiles().isEmpty()) return "";
		const QString parent = dialog.selectedFiles().first();
		if (parent.isEmpty()) return "";
		return MotionForge::Prisma::extractFile(filename.QStr(), parent);
	}

	BoolType file_delete(StringType file)
	{
		return lib_file_delete(file);
	}

	BoolType file_exists(StringType file)
	{
		return lib_file_exists(file);
	}

	void file_find_close()
	{
		deleteAndReset(fileFindIt);
	}

	StringType file_find_first(StringType dir, IntType attr)
	{
		deleteAndReset(fileFindIt);

		int wildCardIndex = dir.IndexOf("*"); // Wildcard not supported (unused in code)
		if (wildCardIndex >= 0)
			dir = dir.Left(wildCardIndex);

		QDir::Filters filters = QDir::NoDotAndDotDot;
		filters |= (attr & 16) ? QDir::Dirs : QDir::Files;

		fileFindIt = new QDirIterator(dir, filters);
		if (fileFindIt->hasNext())
			return filename_name(fileFindIt->next());

		return "";
	}

	StringType file_find_next()
	{
		if (fileFindIt && fileFindIt->hasNext())
			return filename_name(fileFindIt->next());
		
		return "";
	}

	BoolType file_rename(StringType src, StringType dst)
	{
		return lib_file_rename(src, dst);
	}

	void file_text_close(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			delete tFile;
	}

	BoolType file_text_eof(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->IsEof();
		
		return false;
	}

	IntType file_text_open_append(StringType file)
	{
		QFile* qFile = new QFile(file);
		if (qFile->open(QFile::Append | QFile::Text))
			return (new TextFile(qFile, false))->id;
		else
			delete qFile;
		
		return -1;
	}

	IntType file_text_open_read(StringType file)
	{
		QFile* qFile = new QFile(file);
		if (qFile->open(QFile::ReadOnly | QFile::Text))
			return (new TextFile(qFile, true))->id;
		else
			delete qFile;
		
		return -1;
	}

	IntType file_text_open_write(StringType file)
	{
		QFile* qFile = new QFile(file);
		AddPerms(*qFile);
		
		if (qFile->open(QFile::WriteOnly | QFile::Text))
			return (new TextFile(qFile, false))->id;
		else
		{
			WARNING("Could not open file " + file.QStr() + ": " + qFile->errorString());
			delete qFile;
		}
		
		return -1;
	}

	StringType file_text_read_string(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->ReadWord();
		
		return "";
	}

	StringType file_text_readln(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			return tFile->ReadLine();
		
		return "";
	}

	IntType file_text_write_string(IntType id, StringType str)
	{
		if (TextFile* tFile = FindTextFile(id))
			if (tFile->stream)
				*tFile->stream << str;
		
		return 0;
	}

	IntType file_text_writeln(IntType id)
	{
		if (TextFile* tFile = FindTextFile(id))
			if (tFile->stream)
				*tFile->stream << "\n";
		
		return 0;
	}

	StringType filename_change_ext(StringType file, StringType newext)
	{
		QFileInfo info(file);
		return info.path() + "/" + info.completeBaseName() + newext;
	}

	StringType filename_dir(StringType file)
	{
		return QFileInfo(file).path();
	}

	StringType filename_ext(StringType file)
	{
		QString suffix = QFileInfo(file).suffix();
		if (suffix.isEmpty())
			return "";
		
		return "." + suffix;
	}

	StringType filename_name(StringType file)
	{
		return QFileInfo(file).fileName();
	}

	StringType filename_path(StringType file)
	{
		return QFileInfo(file).path() + "/";
	}

	QStringList GetFilenameFilterList(StringType str)
	{
		if (str.IsEmpty())
			return QStringList();

		QStringList list;
		QStringList strSplit = str.Split('|');
		for (IntType i = 0; i < strSplit.size(); i += 2)
		{
			QString name = strSplit.at(i);
			QString filter = strSplit.at(i + 1);
			filter.replace(";", " ");

			IntType parIndex = name.indexOf("(");
			if (parIndex >= 0)
				name = name.left(parIndex - 1);

			list.append(name + " (" + filter + ")");
		}
		
		return list;
	}

	QString GetFilenameFilterDefaultSuffix(StringType str)
	{
		if (str.IsEmpty())
			return "";

		QStringList strSplit = str.Split('|');
		if (strSplit.size() < 2)
			return "";

		QString filter = strSplit.at(1);
		filter.replace(";", " ");
		
		QStringList patterns = filter.split(QChar(' '), Qt::SkipEmptyParts);
		for (const QString& pattern : patterns)
		{
			if (pattern.startsWith("*.") && pattern.size() > 2)
				return pattern.mid(2);
		}
		
		return "";
	}

	StringType get_open_filename_ext(StringType filter, StringType file, StringType dir, StringType caption)
	{
		QFileDialog fd;
		fd.setModal(true);
		fd.setAcceptMode(QFileDialog::AcceptOpen);
		fd.setFileMode(QFileDialog::ExistingFile);
		fd.setNameFilters(GetFilenameFilterList(filter));

		if (file != "")
		{
			if (!file.Contains("/") && !dir.IsEmpty())
				file = dir + "/" + file;
			fd.selectFile(file);
		}
		else if (!dir.IsEmpty())
			fd.setDirectory(dir);
		
		fd.setWindowTitle(caption);
		
		if (!App->ExecDialog(&fd))
			return "";

		QStringList files = fd.selectedFiles();
		if (files.size() > 0)
			return files[0];
		
		return "";
	}

	// Project storage selection uses the platform's native folder dialog
	StringType motionforge_choose_project_folder(StringType current)
	{
		if (App->headless) return "";
		QFileDialog fd;
		fd.setModal(true);
		fd.setWindowTitle("Choose project folder");
		fd.setAcceptMode(QFileDialog::AcceptOpen);
		fd.setFileMode(QFileDialog::Directory);
		fd.setOption(QFileDialog::ShowDirsOnly, true);
		if (QDir(current.QStr()).exists()) fd.setDirectory(current.QStr());
		if (App->ExecDialog(&fd) != QDialog::Accepted || fd.selectedFiles().isEmpty()) return "";
		const QFileInfo info(fd.selectedFiles().first());
		if (!info.isDir() || !info.isWritable())
		{
			QMessageBox message(QMessageBox::Warning, "Project folder",
				"Choose an existing folder that you can write to. Your previous setting has not changed.",
				QMessageBox::Ok);
			App->ExecDialog(&message);
			return "";
		}
		QString path = QDir::fromNativeSeparators(info.absoluteFilePath());
		if (!path.endsWith('/')) path += '/';
		return path;
	}

	StringType get_save_filename_ext(StringType filter, StringType file, StringType dir, StringType caption)
	{
		QFileDialog fd;
		fd.setModal(true);
		fd.setAcceptMode(QFileDialog::AcceptSave);
		fd.setFileMode(QFileDialog::AnyFile);
		fd.setNameFilters(GetFilenameFilterList(filter));
		
		QString defaultSuffix = GetFilenameFilterDefaultSuffix(filter);
		if (!defaultSuffix.isEmpty())
			fd.setDefaultSuffix(defaultSuffix);
		
		if (file != "")
		{
			if (!file.Contains("/") && !dir.IsEmpty())
				file = dir + "/" + file;
			fd.selectFile(file);
		}
		else if (!dir.IsEmpty())
			fd.setDirectory(dir);
		
		fd.setWindowTitle(caption);
		if (!App->ExecDialog(&fd))
			return "";

		QStringList files = fd.selectedFiles();
		if (files.size() > 0)
		{
			QString filename = files[0];
			if (!defaultSuffix.isEmpty() && QFileInfo(filename).suffix().isEmpty())
				filename += "." + defaultSuffix;
			
			return filename;
		}
		
		return "";
	}

	IntType json_decode(StringType json)
	{
		return json_load_from_string(json);
	}
}



