#include "GLWidget.hpp"

#include "AppHandler.hpp"
#include "Asset/Shader.hpp"
#include "Asset/Surface.hpp"
#include "Generated/Scripts.hpp"
#include "GraphicsApiHandler.hpp"
#include "PrimitiveRenderer.hpp"
#include "TexturePage.hpp"
#include "VertexBufferRenderer.hpp"

#include <QDesktopWidget>

namespace CppProject
{
	void GLWidget::initializeGL()
	{
		GFX->Init();

		// Create VAO to enable OpenGL Core
		GFX->glGenVertexArrays(1, &glVboId);
		GL_CHECK_ERROR();

		// Create swapchain
		swapchain[0] = new Surface;
		swapchain[1] = new Surface;

		QWidget::setAttribute(Qt::WA_TransparentForMouseEvents);
	}

	void GLWidget::resizeGL(int width, int height)
	{
		QWidget::update();
	}

	void GLWidget::paintGL()
	{
		if (!widgetRender)
			return;

		GFX->ResetTextureBindings();
		
		RealType scale = devicePixelRatioF();
		GFX->glViewport(0, 0, width() * scale, height() * scale);
		GL_CHECK_ERROR();

		GFX->surface = swapchain[1 - swapchainIndex];
		if (!GFX->surface || GFX->surface->size.isEmpty())
			return;
		Matrix projection = GFX->surface->ortho;
		GFX->surface->ortho = Matrix::Ortho(0, width(), height(), 0, -100, 100);
 
		if (!App->blocked)
		{
			GFX->shader = PR->GetShader();
			GFX->shader->BeginUse();
		}

		GFX->SetCulling(false);
		GFX->glDisable(GL_BLEND);
		
		// Render swapchain surface
		draw_clear_alpha(0, 0.0);
		BoolType texFilter = GFX->texFilter;
		gpu_set_texfilter(width() % GFX->surface->size.width() != 0 || height() % GFX->surface->size.height() != 0);
		draw_surface_ext(GFX->surface->id, 0, 0, RealType(width()) / GFX->surface->size.width(), RealType(height()) / GFX->surface->size.height(), 0.0, -1, 1.0);

		GFX->SubmitBatch();
		GFX->surface->ortho = projection;
		gpu_set_texfilter(texFilter);
		
		GFX->SetCulling(true);
		GFX->glEnable(GL_BLEND);

		if (!App->blocked)
			GFX->shader->EndUse();
	}
}
