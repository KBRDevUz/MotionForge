#pragma once

#include "Common.hpp"
#include "Render/GraphicsApiHandler.hpp"

#include <QMainWindow>
#include <QLineEdit>
#include <QMouseEvent>
#include <QOpenGLWidget>

namespace CppProject
{
	struct GLWidget;
	struct KeyChecker;
	struct FrameBuffer;

	// An application window
	struct AppWindow : QMainWindow
	{
		AppWindow(IntType id);
		~AppWindow();

		// Show window
		void ShowNormal();
		void RestoreEditorFocus();
		void Maximize();
		void UpdateSize();
		void SetFullscreen(BoolType enabled);
		QRect WindowedGeometry() const;
		BoolType WindowedMaximized() const;

		// UI coordinates shared by layout, framebuffer rendering and pointer hit testing
		QSize InterfaceSize() const;
		QPointF ToInterface(const QPointF& point) const;
		QPointF FromInterface(const QPointF& point) const;

		// Returns the current window surface to render to.
		Surface* GetSurface() const;

		// Present the rendered surface on the window.
		void Present();
		bool PrepareRender();

		// Window events
		bool event(QEvent* event) override;
		void resizeEvent(QResizeEvent* event) override;
		void closeEvent(QCloseEvent* event) override;
		void dragEnterEvent(QDragEnterEvent* event) override;
		void dragMoveEvent(QDragMoveEvent* event) override;
		void dropEvent(QDropEvent* event) override;

		// Mouse events
		void mousePressEvent(QMouseEvent* event) override;
		void mouseReleaseEvent(QMouseEvent* event) override;
		void mouseMoveEvent(QMouseEvent* event) override;
		void wheelEvent(QWheelEvent* event) override;

		bool closing = false;
		IntType id = 0;
		QSize newSize = { 0, 0 };
		QByteArray fullscreenRestoreGeometry;
		QRect fullscreenWindowedGeometry;
		BoolType fullscreenWasMaximized = false;
	#if OS_WINDOWS
		Surface* surface = nullptr;
		ID3D11RenderTargetView* d3dRTV = nullptr;
		IDXGISwapChain* d3dSwapchain = nullptr;
		QWidget* d3dWidget = nullptr;
		QSize d3dBufferSize;
	#endif
		GLWidget* glWidget = nullptr;
		KeyChecker* editorKeys = nullptr;

		QHash<IntType, BoolType> mouseDown;
		int mouseWheel = 0;
		QPoint mousePos, mouseLastPos, mouseLockPos;
		QPointF mouseLockWinPos;
		BoolType mouseLocked = false, mouseUnlock = true;

		static BoolType mouseEnableLock;
	};

	// Keyboard checker as a hidden QLineEdit widget
	struct KeyChecker : QLineEdit
	{
		KeyChecker(QWidget* parent);

		void focusOutEvent(QFocusEvent* e) override;
		void keyPressEvent(QKeyEvent* event) override;
		void keyReleaseEvent(QKeyEvent* event) override;
		void mouseDoubleClickEvent(QMouseEvent* event) override { event->ignore(); }
		void mouseMoveEvent(QMouseEvent* event) override { event->ignore(); }
		void mousePressEvent(QMouseEvent* event) override { event->ignore(); }
		void mouseReleaseEvent(QMouseEvent* event) override { event->ignore(); }
		void paintEvent(QPaintEvent* event) override { event->ignore(); }

		BoolType setPos = false;
		QString lastText = "";
	};
}

