#include "NativeDialogTheme.hpp"
#include "LucideIcons.hpp"
#include <QEvent>
#include <QMenu>
#include <QMessageBox>
#include <QFileDialog>
#include <QAbstractButton>

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QToolButton>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QScreen>
#include <QStyle>
#include <QStyleFactory>
#include <QVariant>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#include <algorithm>
#include <cmath>

namespace MotionForge::Ui
{
	QColor Blend(const QColor& background, const QColor& foreground, double opacity)
	{
		opacity = std::clamp(opacity, 0.0, 1.0);
		return QColor::fromRgbF(background.redF() * (1 - opacity) + foreground.redF() * opacity,
			background.greenF() * (1 - opacity) + foreground.greenF() * opacity,
			background.blueF() * (1 - opacity) + foreground.blueF() * opacity);
	}

	// Keep real OS caption buttons, keyboard navigation, snap layouts, and
	// maximize/restore behavior. Unavailable DWM attributes are harmless.
	void ApplyNativeCaption(QWidget* window, const QColor& background, const QColor& text)
	{
#ifdef Q_OS_WIN
		if (!window || !background.isValid() || !text.isValid()) return;
		const auto handle = window->winId();
		const auto key = background.name() + text.name() + QString::number(qulonglong(handle));
		if (window->property("mfCaptionTheme").toString() == key) return;
		window->setProperty("mfCaptionTheme", key);
		using SetAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
		static const auto module = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		static const auto apply = module ? reinterpret_cast<SetAttribute>(GetProcAddress(module, "DwmSetWindowAttribute")) : nullptr;
		if (!apply) return;
		const BOOL dark = background.lightness() < 128 ? TRUE : FALSE;
		const auto hwnd = reinterpret_cast<HWND>(handle);
		// Numeric attribute IDs allow older Windows SDKs to build this code.
		if (FAILED(apply(hwnd, 20, &dark, sizeof(dark)))) apply(hwnd, 19, &dark, sizeof(dark));
		const COLORREF bg = RGB(background.red(), background.green(), background.blue());
		const COLORREF fg = RGB(text.red(), text.green(), text.blue());
		apply(hwnd, 35, &bg, sizeof(bg));
		apply(hwnd, 36, &fg, sizeof(fg));
		// Windows 11 default rounded window corners. Older DWM versions ignore it.
		const DWORD corners = 2;
		apply(hwnd, 33, &corners, sizeof(corners));
#else
		Q_UNUSED(window)
		Q_UNUSED(background)
		Q_UNUSED(text)
#endif
	}

	QString DialogStyleSheet(const DialogTheme& theme)
	{
		const double scale = std::clamp(theme.scale, 0.75, 3.0);
		auto px = [scale](int value) { return QString::number(std::max(1, int(std::round(value * scale)))) + "px"; };
		const QString bg = theme.background.name(), panel = theme.panel.name(), input = theme.input.name();
		const QString text = theme.text.name(), muted = theme.secondary.name(), border = theme.border.name();
		const QString accent = theme.accent.name(), accentText = theme.accentText.name();
		const QString hover = Blend(theme.panel, theme.accent, 0.14).name();
		const QString pressed = Blend(theme.panel, theme.accent, 0.25).name();
		return
			"QDialog, QWidget#motionforgeDialogContent, QWidget#lumiWorkspace, QWidget#lumiSettingsSurface, QWidget#rigInspectorSurface, QWidget#weightPaintControls, QWidget#secondaryMotionControls { background: " + bg + "; color: " + text + "; }"
			"QLabel, QCheckBox, QRadioButton, QGroupBox { color: " + text + "; }"
			"QLabel#dialogTitle, QLabel#title { font-size: " + px(24) + "; font-weight: 600; }"
			"QLabel#sectionTitle { font-size: " + px(16) + "; font-weight: 600; }"
			"QFrame#surfaceCard, QFrame#surface { background: " + panel + "; border: 1px solid " + border + "; border-radius: " + px(10) + "; }"
			"QLabel#pluginIcon { background: " + input + "; border: 1px solid " + border + "; border-radius: " + px(12) + "; color: " + text + "; font-size: " + px(20) + "; font-weight: 600; }"
            "QWidget#lumiConversationSurface { background: " + bg + "; }"
            "QFrame#lumiAssistantMessage { background: " + bg + "; border: 0; border-radius: " + px(9) + "; }"
            "QFrame#lumiUserMessage { background: " + input + "; border: 0; border-radius: " + px(12) + "; }"
            "QFrame#lumiResponseCard { background: transparent; border: 0; }"
            "QFrame#lumiProposalReview, QFrame#lumiCatalogPopup { background: " + panel + "; border: 1px solid " + border + "; border-radius: " + px(9) + "; }"
            "QTextBrowser#lumiMessageBody { background: transparent; border: 0; padding: 0; font-size: " + px(14) + "; color: " + text + "; }"
            "QLabel#lumiContext { background: transparent; color: " + muted + "; padding: " + px(3) + "; }"
            "QFrame#lumiComposerCard { background: " + panel + "; border: 1px solid " + border + "; border-radius: " + px(12) + "; }"
            "QPlainTextEdit#lumiComposer { background: transparent; border: 0; padding: " + px(5) + "; }"
			"QLabel#inlineStatus { background: " + hover + "; color: " + text + "; border: 1px solid " + border + "; border-radius: " + px(6) + "; padding: " + px(6) + "; }"
			"QPushButton#dangerButton:hover { border-color: #ef6262; color: #ef6262; }"
			"QToolTip { background: " + panel + "; color: " + text + "; border: 1px solid " + border + "; padding: " + px(7) + "; }"
			"QLabel#dialogSubtitle, QLabel#secondary { color: " + muted + "; }"
			"QLabel#statusPanel { background: " + panel + "; border: 1px solid " + border + "; border-radius: " + px(8) + "; padding: " + px(12) + "; }"
			"QScrollArea { border: none; background: " + bg + "; }"
			"QGroupBox { background: " + panel + "; border: 1px solid " + border + "; border-radius: " + px(8) + "; margin-top: " + px(12) + "; padding: " + px(12) + "; }"
			"QGroupBox::title { subcontrol-origin: margin; left: " + px(12) + "; padding: 0 " + px(4) + "; }"
			"QPushButton { background: " + panel + "; color: " + text + "; border: 1px solid " + border + "; border-radius: " + px(7) + "; padding: " + px(9) + " " + px(14) + "; }"
			"QPushButton:hover { background: " + hover + "; border-color: " + accent + "; }"
			"QPushButton:pressed { background: " + pressed + "; }"
			"QPushButton:focus { border-color: " + accent + "; }"
			"QPushButton#primaryButton:enabled, QPushButton#primary:enabled, QPushButton#lumiProposalApply:enabled, QPushButton#lumiPresetApply:enabled { background: " + accent + "; color: " + accentText + "; border-color: " + accent + "; }"
			"QPushButton:disabled { color: " + muted + "; background: " + bg + "; border-color: " + border + "; }"
			"QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background: " + input + "; color: " + text + "; border: 1px solid " + border + "; border-radius: " + px(7) + "; padding: " + px(9) + "; selection-background-color: " + accent + "; selection-color: " + accentText + "; }"
			"QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border-color: " + accent + "; }"
            "QDialog#rigWorkspace QDoubleSpinBox#rigNumber { padding: " + px(6) + "; }"
            "QDialog#rigWorkspace QLabel#sectionTitle { font-size: " + px(14) + "; }"
            "QDialog#rigWorkspace QLabel#dialogHeading, QDialog#weightPaintWorkspace QLabel#dialogHeading, QDialog#secondaryMotionWorkspace QLabel#dialogHeading, QDialog#characterStudio QLabel#dialogHeading, QDialog#characterMotionStudio QLabel#dialogHeading { font-size: " + px(20) + "; font-weight: 600; }"
            "QDialog#weightPaintWorkspace QLabel#sectionTitle, QDialog#weightPaintWorkspace QLabel#weightBoneHeading, QDialog#secondaryMotionWorkspace QLabel#sectionTitle { font-size: " + px(13) + "; font-weight: 600; }"
            "QDialog#weightPaintWorkspace QPushButton, QDialog#secondaryMotionWorkspace QPushButton, QDialog#characterStudio QPushButton, QDialog#characterMotionStudio QPushButton { padding: " + px(7) + " " + px(10) + "; }"
            "QDialog#weightPaintWorkspace QComboBox, QDialog#secondaryMotionWorkspace QComboBox, QDialog#secondaryMotionWorkspace QDoubleSpinBox, QDialog#secondaryMotionWorkspace QSpinBox { padding: " + px(6) + "; }"
            "QDialog#rigWorkspace QTabBar::tab { padding: " + px(7) + " " + px(9) + "; }"
            "QDialog#rigWorkspace QTabWidget::pane { border: none; }"
            "QComboBox#rigTarget { padding-right: " + px(28) + "; }"
            "QComboBox#rigTarget::down-arrow { image: none; }"
            "QComboBox#lumiUnifiedModel, QComboBox#lumiModelEffort, QComboBox#lumiSceneTarget, QComboBox#lumiSceneEffect { padding-right: " + px(25) + "; }"
            "QComboBox#lumiUnifiedModel::drop-down, QComboBox#lumiModelEffort::drop-down, QComboBox#lumiSceneTarget::drop-down, QComboBox#lumiSceneEffect::drop-down { border: none; width: " + px(24) + "; subcontrol-origin: border; subcontrol-position: top right; }"
			"QComboBox QAbstractItemView { background: " + panel + "; color: " + text + "; selection-background-color: " + accent + "; selection-color: " + accentText + "; }"
			"QListWidget, QListView, QPlainTextEdit, QTextBrowser, QTableView, QTreeView { background: " + input + "; color: " + text + "; border: 1px solid " + border + "; border-radius: " + px(8) + "; padding: " + px(5) + "; }"
            "QListWidget::item, QListView::item { padding: " + px(9) + "; border-radius: " + px(5) + "; }"
            "QListWidget::item:hover, QListView::item:hover { background: " + hover + "; }"
            "QListWidget::item:selected, QListView::item:selected { background: " + pressed + "; color: " + text + "; }"
            "QTreeView, QTableView { alternate-background-color: " + panel + "; gridline-color: " + border + "; selection-background-color: " + pressed + "; selection-color: " + text + "; }"
            "QTreeView::item, QTableView::item { padding: " + px(6) + "; }"
            "QTreeView::item:hover, QTableView::item:hover { background: " + hover + "; }"
            "QTreeView::item:selected, QTableView::item:selected { background: " + pressed + "; color: " + text + "; }"
            "QHeaderView::section { background: " + panel + "; color: " + muted + "; border: 0; padding: " + px(8) + "; }"
            "QToolButton { background: " + panel + "; color: " + text + "; padding: " + px(6) + "; border-radius: " + px(6) + "; }"
            "QToolButton:hover, QToolButton:checked { background: " + hover + "; }"
            "QDialog#lumiSettings QLabel, QDialog#lumiSettings QLineEdit, QDialog#lumiSettings QCheckBox, QDialog#lumiSettings QComboBox, QDialog#lumiSettings QSpinBox, QDialog#lumiSettings QListWidget, QDialog#lumiSettings QPushButton { font-size: " + px(14) + "; }"
            "QDialog#lumiSettings QLabel#dialogTitle { font-size: " + px(20) + "; font-weight: 600; }"
            "QLabel#lumiBrand { font-size: " + px(14) + "; font-weight: 600; }"
            "QWidget#lumiWorkspace QLabel#dialogSubtitle { font-size: " + px(12) + "; }"
            "QWidget#lumiWorkspace QLabel#sectionTitle { font-size: " + px(13) + "; }"
            "QPlainTextEdit#lumiComposer, QToolButton#lumiModelPicker { font-size: " + px(13) + "; }"
            "QToolButton#lumiIconAction { background: transparent; padding: 0; border: 0; border-radius: 6px; }"
            "QToolButton#lumiIconAction:hover, QToolButton#lumiIconAction:checked, QToolButton#lumiIconAction:focus { background: " + hover + "; }"
            "QToolButton#lumiModelPicker { background: " + input + "; border: 1px solid " + border + "; border-radius: 8px; padding: 0; }"
            "QToolButton#lumiModelPicker:hover, QToolButton#lumiModelPicker:focus { border-color: " + accent + "; }"
            "QPushButton#lumiSend, QPushButton#lumiStop { background: " + pressed + "; color: " + text + "; padding: 0; border: 1px solid " + accent + "; border-radius: 9px; }"
            "QPushButton#lumiSend:hover, QPushButton#lumiStop:hover { background: " + hover + "; }"
            "QListWidget#lumiHistoryList { background: transparent; border: 0; }"
            "QListWidget#settingsCategoryList { background: transparent; border: 0; }"
            "QLabel#lumiRequestStatus { color: " + muted + "; font-size: " + px(12) + "; }"
            "QToolButton:pressed { background: " + pressed + "; }"
            "QToolButton:disabled, QCheckBox:disabled, QRadioButton:disabled { color: " + muted + "; }"
            "QTabWidget::pane { border: 1px solid " + border + "; border-radius: " + px(7) + "; }"
            "QTabBar::tab { background: " + bg + "; color: " + muted + "; padding: " + px(8) + " " + px(14) + "; margin-right: 2px; }"
            "QTabBar::tab:selected { background: " + panel + "; color: " + text + "; border-bottom: 2px solid " + accent + "; }"
            "QTabBar::tab:hover { background: " + hover + "; }"
            "QMenu { background: " + panel + "; color: " + text + "; border: 1px solid " + border + "; padding: " + px(4) + "; }"
            "QMenu::item { padding: " + px(7) + " " + px(18) + "; border-radius: " + px(4) + "; }"
            "QMenu::item:selected { background: " + pressed + "; }"
            "QMenu::item:disabled { color: " + muted + "; }"
            "QMenu::separator { background: " + border + "; height: 1px; margin: " + px(4) + " " + px(8) + "; }"
            "QSlider::groove:horizontal { background: " + border + "; height: " + px(4) + "; border-radius: 2px; }"
            "QSlider::handle:horizontal { background: " + accent + "; width: " + px(14) + "; margin: -" + px(5) + " 0; border-radius: " + px(7) + "; }"
            "QSplitter::handle { background: " + border + "; }"
            "QFrame[frameShape='4'] { color: " + border + "; }"
            "QCheckBox, QRadioButton { spacing: " + px(8) + "; }"
			"QCheckBox::indicator, QRadioButton::indicator { width: " + px(17) + "; height: " + px(17) + "; }"
			"QCheckBox:focus, QRadioButton:focus { color: " + accent + "; }"
			"QComboBox::drop-down { border: 0; width: " + px(22) + "; }"
			"QAbstractItemView { outline: 0; }"
			"QPushButton#danger { color: #ef6262; }"
			"QProgressBar { border: 1px solid " + border + "; background: " + input + "; color: " + text + "; border-radius: " + px(7) + "; min-height: " + px(14) + "; text-align: center; }"
			"QProgressBar#lumiActivity { border: 0; min-height: 3px; max-height: 3px; }"
            "QProgressBar::chunk { background: " + accent + "; border-radius: 1px; }"
			"QScrollBar:vertical { background: " + bg + "; width: " + px(10) + "; margin: 0; }"
			"QScrollBar::handle:vertical { background: " + border + "; border-radius: " + px(5) + "; min-height: " + px(24) + "; }"
			"QScrollBar::handle:vertical:hover { background: " + muted + "; }"
			"QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
			"QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }"
            "QScrollBar:horizontal { background: " + bg + "; height: " + px(10) + "; margin: 0; }"
            "QScrollBar::handle:horizontal { background: " + border + "; border-radius: " + px(5) + "; min-width: " + px(24) + "; }"
            "QScrollBar::handle:horizontal:hover { background: " + muted + "; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
            "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; }";
	}

	namespace
	{
		DialogTheme currentTheme;

		void ApplyActionIcons(QDialog* dialog, const DialogTheme& theme)
		{
			for (auto* box : dialog->findChildren<QDialogButtonBox*>())
			for (auto* button : box->buttons())
			{
				const auto standard = box->standardButton(button);
				QString name;
				bool primary = false;
				switch (standard)
				{
					case QDialogButtonBox::Ok: case QDialogButtonBox::Yes:
					case QDialogButtonBox::Apply: primary = true; name = "check"; break;
					case QDialogButtonBox::Open: primary = true; name = "folder-open"; break;
					case QDialogButtonBox::Save: primary = true; name = "save"; break;
					case QDialogButtonBox::Close: case QDialogButtonBox::Cancel:
					case QDialogButtonBox::No: name = "x"; break;
					case QDialogButtonBox::Reset: case QDialogButtonBox::RestoreDefaults: name = "rotate-ccw"; break;
					case QDialogButtonBox::Discard: name = "trash"; break;
					case QDialogButtonBox::Help: name = "help"; break;
					default: break;
				}
				if (primary) button->setObjectName("primaryButton");
				if (!name.isEmpty()) button->setIcon(LineIcon(name, primary ? theme.accentText : theme.text));
			}
			for (auto* button : dialog->findChildren<QPushButton*>())
			{
				const QString icon = button->property("mfIcon").toString();
				if (!icon.isEmpty()) button->setIcon(LineIcon(icon,
					button->objectName() == "primary" || button->objectName() == "primaryButton" ? theme.accentText : theme.text));
			}
            for (auto* button : dialog->findChildren<QToolButton*>())
            {
                const auto icon = button->property("mfIcon").toString();
                if (!icon.isEmpty()) button->setIcon(LineIcon(icon, theme.text, 18));
            }
			if (auto* msg = qobject_cast<QMessageBox*>(dialog))
			{
				QString icon;
				QColor color = theme.accent;
				switch (msg->icon())
				{
					case QMessageBox::Critical: icon = "circle-alert"; color = QColor("#eb6267"); break;
					case QMessageBox::Warning: icon = "alert-triangle"; color = QColor("#e3a64e"); break;
					case QMessageBox::Information: icon = "info"; break;
					case QMessageBox::Question: icon = "help"; break;
					default: break;
				}
				if (!icon.isEmpty()) msg->setIconPixmap(LineIcon(icon, color, 36).pixmap(36,36));
			}
		}

		// Theme custom modals, but never replace native file/folder dialogs.
		class NativeUiFilter final : public QObject
		{
		public:
			explicit NativeUiFilter(QObject* parent):QObject(parent) {}
			bool eventFilter(QObject* object, QEvent* event) override
			{
				if (event->type() == QEvent::Show)
				{
					if (auto* dialog = qobject_cast<QDialog*>(object))
					{
						if (!dialog->property("motionforgeThemeApplied").toBool())
							ApplyDialogTheme(dialog, currentTheme);
					}
					else if (auto* menu = qobject_cast<QMenu*>(object))
						menu->setStyleSheet(DialogStyleSheet(currentTheme));
				}
				return false;
			}
		};
	}

	void InstallNativeUi(QApplication* app)
	{
		if (app) app->installEventFilter(new NativeUiFilter(app));
	}

	void ApplyDialogTheme(QDialog* dialog, const DialogTheme& theme)
	{
		if (!dialog || qobject_cast<QFileDialog*>(dialog) || dialog->property("motionforgeThemeApplied").toBool())
			return;
		dialog->setProperty("motionforgeThemeApplied", true);
		currentTheme = theme;
		if (QStyle* style = QStyleFactory::create("Fusion"))
		{
			style->setParent(dialog);
			dialog->setStyle(style);
		}
		QPalette palette = dialog->palette();
		palette.setColor(QPalette::Window, theme.background);
		palette.setColor(QPalette::WindowText, theme.text);
		palette.setColor(QPalette::Base, theme.input);
		palette.setColor(QPalette::AlternateBase, theme.panel);
		palette.setColor(QPalette::Text, theme.text);
		palette.setColor(QPalette::Button, theme.panel);
		palette.setColor(QPalette::ButtonText, theme.text);
		palette.setColor(QPalette::Highlight, theme.accent);
		palette.setColor(QPalette::HighlightedText, theme.accentText);
		palette.setColor(QPalette::Disabled, QPalette::Text, theme.secondary);
		palette.setColor(QPalette::Disabled, QPalette::ButtonText, theme.secondary);
		dialog->setPalette(palette);
		ApplyNativeCaption(dialog, theme.panel, theme.text);
		QFont font = QApplication::font();
		#ifndef Q_OS_WIN
		if (QFontDatabase().families().contains("Noto Sans"))
			font.setFamily("Noto Sans");
#endif
		font.setPixelSize(std::max(10, int(std::round(13 * std::clamp(theme.scale, 0.75, 3.0)))));
		dialog->setFont(font);
		dialog->setStyleSheet(DialogStyleSheet(theme));
		ApplyActionIcons(dialog, theme);

		QScreen* screen = dialog->parentWidget() ? dialog->parentWidget()->screen() : QGuiApplication::primaryScreen();
		if (!screen)
			return;
		QRect available = screen->availableGeometry().adjusted(24, 24, -24, -24);
		const double scale = std::clamp(theme.scale, 0.75, 3.0);
		QSize desired(int(dialog->width() * scale), int(dialog->height() * scale));
		dialog->setMinimumSize(std::min(int(dialog->minimumWidth() * scale), available.width()),
			std::min(int(dialog->minimumHeight() * scale), available.height()));
		dialog->setMaximumSize(available.size());
		dialog->resize(desired.boundedTo(available.size()).expandedTo(dialog->minimumSize()));
		dialog->move(available.center() - QPoint(dialog->width() / 2, dialog->height() / 2));
	}
}




