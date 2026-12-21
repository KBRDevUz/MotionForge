#include "Generated/GmlFunc.hpp"
#include "Generated/Scripts.hpp"

#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "Asset/Buffer.hpp"
#include "Asset/Shader.hpp"
#include "Asset/Surface.hpp"
#include "Asset/VertexBuffer.hpp"
#include "Render/GLWidget.hpp"
#include "Render/GraphicsApiHandler.hpp"
#include "Render/MeshSkin.hpp"
#include "SecondaryMotion/MeshMotionCache.hpp"
#include "SecondaryMotion/LiveMeshMotion.hpp"
#include <map>
#include "UI/MeshMotionStudio.hpp"
#include "Rig/WeightPaintStorage.hpp"
#include "UI/WeightPaintWorkspace.hpp"
#include <QJsonDocument>
#include <QJsonArray>
#include "Render/PrimitiveRenderer.hpp"
#include "Render/Raycast.hpp"
#include "Render/VertexBufferRenderer.hpp"

namespace CppProject
{
	IntType gpu_get_blendmode()
	{
		if (GFX->blendSrcFactor == bm_src_alpha && GFX->blendDstFactor == bm_one)
			return bm_add;
		
		if (GFX->blendSrcFactor == bm_zero && GFX->blendDstFactor == bm_inv_src_color)
			return bm_subtract;
		
		if (GFX->blendSrcFactor == bm_src_alpha && GFX->blendDstFactor == bm_inv_src_color)
			return bm_max;

		return bm_normal;
	}

	IntType gpu_get_cullmode()
	{
		return (GFX->culling ? cull_counterclockwise : cull_noculling);
	}

	BoolType gpu_get_tex_filter()
	{
		return GFX->texFilter;
	}

	IntType gpu_get_tex_mip_bias()
	{
		return GFX->lodBias;
	}

	IntType gpu_get_tex_mip_enable()
	{
		return GFX->mipMap ? mip_on : mip_off;
	}

	BoolType gpu_get_texfilter_ext(IntType sampler)
	{
		return GFX->shader->samplerState[sampler].filter;
	}

	void gpu_set_alphatestenable(BoolType)
	{
		// Do nothing
	}

	void gpu_set_alphatestref(IntType)
	{
		// Do nothing
	}

	void gpu_set_blendenable(BoolType enabled)
	{
		GFX->SetBlending(enabled);
	}

	void gpu_set_colorwriteenable(BoolType red, BoolType green, BoolType blue, BoolType alpha)
	{
		GFX->SetColorWrite(red, green, blue, alpha);
	}

	void gpu_set_blendmode_ext_sepalpha(IntType src, IntType dest, IntType alphasrc, IntType alphadest)
	{
		GFX->SetBlendingFuncs(src, dest, alphasrc, alphadest);
	}

	void gpu_set_blendmode_ext(IntType src, IntType dest)
	{
		gpu_set_blendmode_ext_sepalpha(src, dest, src, dest);
	}

	void gpu_set_blendmode(IntType mode)
	{
		switch (mode)
		{
			case bm_normal:		gpu_set_blendmode_ext(bm_src_alpha, bm_inv_src_alpha); break;
			case bm_add:		gpu_set_blendmode_ext(bm_src_alpha, bm_one); break;
			case bm_subtract:	gpu_set_blendmode_ext(bm_zero, bm_inv_src_color); break;
			case bm_max:		gpu_set_blendmode_ext(bm_src_alpha, bm_inv_src_color); break;
		}
	}

	void gpu_set_cullmode(IntType mode)
	{
		GFX->SetCulling(mode == cull_counterclockwise);
	}

	void gpu_set_tex_filter(BoolType enabled)
	{
		for (IntType s = 0; s < GFX->shader->numSamplers; s++)
		{
			Shader::SamplerState& state = GFX->shader->samplerState[s];
			if (state.filter == enabled)
				continue;

			GFX->SubmitBatch();

			state.filter = enabled;
			state.changed = true;
		}

		GFX->texFilter = enabled;
	}

	void gpu_set_tex_filter_ext(IntType sampler, BoolType enabled)
	{
		Shader::SamplerState& state = GFX->shader->samplerState[sampler];
		if (state.filter == enabled)
			return;

		GFX->SubmitBatch();

		state.filter = enabled;
		state.changed = true;
	}

	void gpu_set_texrepeat(BoolType enabled)
	{
		IntType enabledInt = enabled ? 1 : 0;
		for (IntType s = 0; s < GFX->shader->numSamplers; s++)
		{
			if (GFX->shader->samplerRepeat[s] == enabledInt)
				continue;

			GFX->SubmitBatch();

			GFX->shader->samplerRepeat[s] = enabledInt;
			GFX->shader->samplerUniformsChanged = true;
		}

		GFX->texRepeat = enabled;
	}

	void gpu_set_texrepeat_ext(IntType sampler, BoolType enabled)
	{
		IntType enabledInt = enabled ? 1 : 0;
		if (GFX->shader->samplerRepeat[sampler] == enabledInt)
			return;

		GFX->SubmitBatch();

		GFX->shader->samplerRepeat[sampler] = enabledInt;
		GFX->shader->samplerUniformsChanged = true;
	}

	void gpu_set_tex_max_mip(IntType maxmip)
	{
		GFX->SetMaxMip(maxmip);
	}

	void gpu_set_tex_mip_bias(IntType bias)
	{
		GFX->SetLODBias(bias);

		for (IntType s = 0; s < GFX->shader->numSamplers; s++)
			GFX->shader->samplerState[s].changed = true;
	}

	void gpu_set_tex_mip_enable(IntType mode)
	{
		BoolType enabled = (mode == mip_on);
		if (GFX->mipMap == enabled)
			return;

		GFX->SubmitBatch();

		GFX->mipMap = enabled;

		for (IntType s = 0; s < GFX->shader->numSamplers; s++)
		{
			Shader::SamplerState& state = GFX->shader->samplerState[s];
			state.mipMap = enabled;
			state.changed = true;
		}
	}

	void gpu_set_tex_mip_filter_ext(IntType sampler, IntType filter)
	{
		// Always linear
	}

	void gpu_set_tex_mip_filter(IntType filter)
	{
		// Always linear
	}

	void gpu_set_tex_repeat(BoolType enabled)
	{
		gpu_set_texrepeat(enabled);
	}

	void gpu_set_texfilter_ext(IntType sampler, BoolType enabled)
	{
		gpu_set_tex_filter_ext(sampler, enabled);
	}

	void gpu_set_texfilter(BoolType enabled)
	{
		return gpu_set_tex_filter(enabled);
	}

	void gpu_set_ztestenable(BoolType enabled)
	{
		GFX->SetDepthTest(enabled);
	}

	void gpu_set_zfunc(IntType func)
	{
		GFX->SetDepthFunc(func);
	}

	void gpu_set_zwriteenable(BoolType enabled)
	{
		GFX->SetDepthWrite(enabled);
	}

	MatrixType matrix_build_lookat(RealType xfrom, RealType yfrom, RealType zfrom, RealType xto, RealType yto, RealType zto, RealType xup, RealType yup, RealType zup)
	{
		return Matrix::LookAt(
			{ xfrom, yfrom, zfrom },
			{ xto, yto, zto },
			{ xup, yup, zup }
		);
	}

	MatrixType matrix_build_projection_ortho(RealType width, RealType height, RealType znear, RealType zfar)
	{
		return Matrix::Ortho(0, width, 0, height, znear, zfar);
	}

	MatrixType matrix_build_projection_perspective_fov(RealType fov, RealType aspect, RealType znear, RealType zfar)
	{
		return Matrix::Perspective(fov, aspect, znear, zfar);
	}

	MatrixType matrix_build(RealType posX, RealType posY, RealType posZ, RealType rotX, RealType rotY, RealType rotZ, RealType scaleX, RealType scaleY, RealType scaleZ)
	{
		BoolType noPos = (posX == 0.0 && posY == 0.0 && posZ == 0.0);
		BoolType noRot = (rotX == 0.0 && rotY == 0.0 && rotZ == 0.0);
		BoolType noScale = (scaleX == 1.0 && scaleY == 1.0 && scaleZ == 1.0);

		if (noPos && noRot && noScale)
			return Matrix::Identity();

		if (!noPos && noRot && noScale)
			return Matrix::Translation(posX, posY, posZ);

		if (noPos && noRot && !noScale)
			return Matrix::Scale(scaleX, scaleY, scaleZ);

		if (noPos && !noRot && noScale)
			return Matrix::Rotation(rotX, rotY, rotZ).GetTransposed();

		return (Matrix::Scale(scaleX, scaleY, scaleZ) *
			   Matrix::Rotation(rotX, rotY, rotZ)).GetTransposed() *
			   Matrix::Translation(posX, posY, posZ);
	}

	MatrixType matrix_get(IntType type)
	{
		switch (type)
		{
			case matrix_world:		return GFX->matrixM;
			case matrix_view:		return GFX->matrixV;
			case matrix_projection:	return GFX->matrixP;
		}

		return MatrixType();
	}

	MatrixType matrix_inverse(MatrixType mat)
	{
		return mat.matrix.GetInversed();
	}

	MatrixType matrix_multiply(MatrixType m1, MatrixType m2)
	{
		return m1.matrix * m2.matrix;
	}

	void matrix_set(IntType type, MatrixType mat)
	{
		if (type == matrix_projection)
		{
			// Flip 2nd column
			mat.matrix.m[1] *= -1;
			mat.matrix.m[5] *= -1;
			mat.matrix.m[9] *= -1;
			mat.matrix.m[13] *= -1;
		}

		GFX->SetMatrix(type, mat.matrix);
	}

	VecType matrix_transform_vertex(MatrixType m, RealType x, RealType y, RealType z)
	{
		return m.matrix * VecType(x, y, z);
	}

	IntType shader_get_sampler_index(IntType id, StringType name)
	{
		if (Shader* shader = FindShader(id))
			return shader->GetSamplerIndex(name);
		
		return -1;
	}

	IntType shader_get_uniform(IntType id, StringType name)
	{
		if (Shader* shader = FindShader(id))
			return shader->GetUniformIndex(name);
		
		return -1;
	}

	BoolType shader_is_compiled(IntType id)
	{
		if (Shader* shader = FindShader(id))
			return shader->IsLoaded();
		
		return false;
	}

	void shader_reset()
	{
		if (GFX->shader == PR->GetShader())
			WARNING("shader_reset on default shader");

		GFX->SubmitBatch();

		GFX->shader->EndUse();
		GFX->shader = PR->GetShader();
		GFX->shader->BeginUse();
	}

	void shader_set_uniform_f_array(IntType handle, VarType arr)
	{
		// Unused
	}

	void shader_set_uniform_f(VarType args)
	{
		// Unused
	}

	void shader_set_uniform_i_array(IntType, ArrType)
	{
		// Unused
	}

	void shader_set_uniform_i(VarType args)
	{
		// Unused
	}

	void shader_set(IntType id)
	{
		if (Shader* shader = FindShader(id))
		{
			GFX->SubmitBatch();

			GFX->shader->EndUse();
			GFX->shader = shader;
			GFX->shader->BeginUse();

			// Update shader with latest matrices
			GFX->shader->SubmitMatrix(Shader::M, GFX->matrixM);
			GFX->shader->SubmitMatrix(Shader::V, GFX->matrixV);
			GFX->shader->SubmitMatrix(Shader::P, GFX->matrixP);
		}
	}

	BoolType shaders_are_supported()
	{
		return true;
	}

	void surface_copy(IntType dest, IntType x, IntType y, IntType src)
	{
		surface_set_target(dest);

		draw_clear_alpha(0, 0);
		draw_surface(src, x, y);

		surface_reset_target();
	}

	IntType surface_create(VarArgs args)
	{
		IntType format = args.Size() > 2 ? args[2].ToInt() : surface_rgba8unorm;
		return (new Surface({ (int)args[0].ToInt(), (int)args[1].ToInt() }, format))->id;
	}

	BoolType surface_exists(IntType id)
	{
		return (FindSurface(id) != nullptr);
	}

	void surface_free(IntType id)
	{
		if (Surface* surf = FindSurface(id))
		{
			GFX->SubmitBatch();
			delete surf;
		}
	}

	IntType surface_get_height(IntType id)
	{
		if (Surface* surf = FindSurface(id))
			return surf->size.height();
		
		return -1;
	}

	IntType surface_get_texture(IntType id)
	{
		if (Surface* surf = FindSurface(id))
			return surf->frameBuffer->GetColorTexId();
		
		return -1;
	}

	IntType surface_get_width(IntType id)
	{
		if (Surface* surf = FindSurface(id))
			return surf->size.width();
		
		return -1;
	}

	VarType surface_getpixel(IntType id, IntType x, IntType y)
	{
		if (Surface* surf = FindSurface(id))
		{
			GFX->SubmitBatch();

			switch (surf->frameBuffer->format)
			{
				case surface_r16float:
				case surface_rgba16float:
				case surface_r32float:
				case surface_rgba32float:
					return (ArrType)surf->GetColorFloat(QPoint(x, y));
			}

			return GFX->QColorToInt(surf->GetColor(QPoint(x, y)));
		}
		
		return -1;
	}

	IntType surface_getpixel_ext(IntType id, IntType x, IntType y)
	{
		if (Surface* surf = FindSurface(id))
		{
			GFX->SubmitBatch();
			QColor color = surf->GetColor(QPoint(x, y));

			return GFX->QColorToInt(color) | ((IntType)color.alpha() << 24);
		}

		return -1;
	}

	IntType surface_get_target()
	{
		return (GFX->surface == AppWin->GetSurface() ? -1 : GFX->surface->id);
	}

	void surface_reset_target()
	{
		Surface* defaultSurface = App->headless ? App->headlessSurface : AppWin->GetSurface();
		if (GFX->surface == defaultSurface)
		{
			WARNING("Invalid surface_reset_target");
			return;
		}

		GFX->SubmitBatch();
		GFX->ResetMRT();

		GFX->surface->EndUse();
		GFX->surface = defaultSurface;
		GFX->surface->BeginUse();

		GFX->ClipResume();
	}

	void surface_resize(IntType id, IntType width, IntType height)
	{
		if (Surface* surf = FindSurface(id))
			surf->Resize({ (int)width, (int)height });
	}

	void surface_save(IntType id, StringType filename)
	{
		if (Surface* surf = FindSurface(id))
		{
			GFX->SubmitBatch();
			surf->ToImage().save(filename);
		}
	}

	IntType surface_set_target_ext(IntType index, IntType id)
	{
		if (index == 0)
			surface_set_target(id);
		
		if (Surface* surf = FindSurface(id))
		{
			surf->ClearColorCache();
			GFX->SetMRTIndex(index, surf->frameBuffer);
			return 1;
		}

		return -1;
	}

	IntType surface_set_target(IntType id)
	{
		if (Surface* surf = FindSurface(id))
		{
			GFX->SubmitBatch();

			GFX->ClipSuspend();
			GFX->ResetMRT();

			GFX->surface->EndUse();
			GFX->surface = surf;

			if (GFX->surface->BeginUse())
				return 1;
		}
		
		WARNING("surface_set_target failed for id " + NumStr(id));

		return -1;
	}

	void texture_set_stage(IntType stage, IntType tex)
	{
		if (GFX->shader->IsLoaded())
			GFX->shader->SubmitTexture(stage, tex);
	}

	void vertex_begin(IntType buffer, IntType format)
	{
		// Do nothing
	}

	IntType vertex_create_buffer()
	{
		return (new VertexBuffer)->id;
	}

	IntType vertex_create_buffer_from_buffer(IntType, IntType)
	{
		// Unused
		return 0;
	}

	void vertex_delete_buffer(IntType id)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(id))
			delete vbuf;
	}

    namespace
    {
        namespace WP=MotionForge::WeightPaint;
        WP::Mat4 readWeightMatrix(const VarType& value)
        {
            WP::Mat4 result{};
            if(value.IsMatrix())
                for(IntType i=0;i<16;++i)result[i]=value.Mat().matrix.m[i];
            else if(value.IsArray()&&value.Arr().Size()==16)
            {
                for(IntType i=0;i<16;++i)
                {
                    MotionForge::Rig::check(value.Arr().ValueRef(i).IsAnyReal(),"Invalid matrix number");
                    result[i]=value.Arr().RealValue(i);
                }
            }
            else MotionForge::Rig::check(false,"Invalid skin matrix layout");
            MotionForge::Rig::check(MotionForge::MeshSkin::validMatrix(result),"Invalid skin matrix");
            return result;
        }
        WP::Source readWeightSource(IntType id,const StringType& boneNames,const VarType& bindRef,const VarType& weightsRef)
        {
            using MotionForge::Rig::check;
            const auto* buffer=FindVertexBuffer(id);
            check(buffer&&buffer->valid&&buffer->completed&&buffer->numIndices>=3&&
                buffer->numIndices<=WP::CornerLimit&&buffer->numIndices%3==0&&
                buffer->vertexData.Size()>=buffer->numVertices&&buffer->indexData.Size()>=buffer->numIndices,
                "This mesh is not available for editable skin weights (maximum 120,000 triangle corners)");
            check(boneNames.QStr().size()<=4*1024*1024&&bindRef.IsArray()&&weightsRef.IsArray(),"Invalid skin input");
            const auto document=QJsonDocument::fromJson(boneNames.QStr().toUtf8());
            const auto names=document.array();
            const auto& binds=bindRef.Arr();
            const auto& weights=weightsRef.Arr();
            check(document.isArray()&&names.size()>=1&&names.size()<=WP::BoneLimit&&binds.Size()==names.size()&&
                weights.Size()==buffer->numIndices,"Skin joints or source weights do not match the mesh");
            WP::Source source;
            for(int i=0;i<names.size();++i)
            {
                check(names[i].isString(),"Invalid skin joint name");
                source.names.append(names[i].toString());
                source.inverseBinds.push_back(readWeightMatrix(binds.ValueRef(i)));
            }
            source.positions.reserve(buffer->numIndices);source.uv.reserve(buffer->numIndices);source.imported.reserve(buffer->numIndices);
            for(IntType i=0;i<buffer->numIndices;++i)
            {
                const auto index=buffer->indexData.Value(i);
                check(index<buffer->numVertices,"Invalid skin triangle index");
                const auto vertex=buffer->vertexData.Value(index);
                source.positions.push_back({vertex.x,vertex.y,vertex.z});
                source.uv.push_back({vertex.u,vertex.v});
                const auto& value=weights.ValueRef(i);
                check(value.IsArray()&&value.Arr().Size()<=8&&value.Arr().Size()%2==0,"Invalid source skin row");
                const auto& row=value.Arr();
                WP::Row result;
                for(IntType j=0;j<row.Size();j+=2)
                {
                    check(row.ValueRef(j).IsAnyReal()&&row.ValueRef(j+1).IsAnyReal(),"Invalid source skin influence");
                    const auto joint=row.RealValue(j),weight=row.RealValue(j+1);
                    check(std::isfinite(joint)&&joint>=0&&std::floor(joint)==joint&&joint<names.size()&&
                        std::isfinite(weight)&&weight>=0&&weight<=1.00001,"Invalid source joint or weight");
                    result.push_back({static_cast<std::size_t>(joint),weight});
                }
                source.imported.push_back(std::move(result));
            }
            WP::prepareSource(source);
            return source;
        }
        ArrType weightRowsToGml(const WP::Rows& rows)
        {
            ArrType output;
            for(const auto& row:rows)
            {
                ArrType values;
                for(const auto& influence:row)
                {
                    values.Append(static_cast<IntType>(influence.bone));
                    values.Append(static_cast<RealType>(influence.weight));
                }
                output.Append(values);
            }
            return output;
        }
    }

    // A scene instance owns an override; immutable library resources remain
    // shared. Decode once when the timeline's skinned geometry is invalidated.
    ArrType motionforge_weight_decode(IntType source,StringType names,VarType binds,VarType original,StringType data)
    {
        try
        {
            if(data.QStr().size()>2721000)return {};
            const auto mesh=readWeightSource(source,names,binds,original);
            return weightRowsToGml(WP::loadOverride(mesh,data.QStr()));
        }
        catch(const std::exception&){return {};}
    }

    StringType motionforge_weight_workspace(IntType source,StringType names,VarType binds,VarType original,
                                           VarType pose,StringType data,StringType label)
    {
        if(App->headless)return "";
        try
        {
            if(data.QStr().size()>2721000)return "ERROR: Weight override exceeds its size limit.";
            const auto mesh=readWeightSource(source,names,binds,original);
            WP::Rows initial=mesh.imported;
            if(!data.QStr().isEmpty())
            {
                try{initial=WP::loadOverride(mesh,data.QStr());}
                catch(const std::exception&){return "ERROR: Saved weights do not match this source mesh. Reset the affected shape override in the Inspector before repainting.";}
            }
            std::vector<WP::Mat4> matrices;
            if(pose.IsArray()&&pose.Arr().Size()==mesh.names.size())
            {
                try{for(IntType i=0;i<pose.Arr().Size();++i)matrices.push_back(readWeightMatrix(pose.Arr().ValueRef(i)));}
                catch(const std::exception&){matrices.clear();}
            }
            MotionForge::Ui::WeightPaintWorkspace dialog(WP::Mesh(mesh.positions,mesh.pivots,initial),
                mesh.imported,mesh.names,std::move(matrices),label.QStr().left(256));
            if(App->ExecDialog(&dialog)!=QDialog::Accepted||!dialog.acceptedWeights())return "";
            const auto originalBytes=WP::encodeWeights(mesh.imported,mesh.inverseBinds.size());
            const auto editedBytes=WP::encodeWeights(dialog.weights(),mesh.inverseBinds.size());
            if(originalBytes==editedBytes)return data.QStr().isEmpty()?QString():QString("RESET");
            if(WP::encodeWeights(initial,mesh.inverseBinds.size())==editedBytes)return "";
            return WP::storeOverride(mesh,dialog.weights());
        }
        catch(const std::exception& e){return "ERROR: "+QString::fromUtf8(e.what()).left(512);}
    }

	IntType motionforge_mesh_skin(IntType buffer, IntType source, VarType weightsRef, VarType matricesRef)
	{
		using namespace MotionForge::MeshSkin;
		VertexBuffer* original = FindVertexBuffer(source);
		if (!original || !original->valid || !original->completed || buffer == source ||
			original->numIndices < 3 || original->numIndices > 750000 || original->numIndices % 3 != 0 ||
			original->vertexData.Size() < original->numVertices || original->indexData.Size() < original->numIndices ||
			!weightsRef.IsArray() || !matricesRef.IsArray())
			return -1;

		const ArrType& weights = weightsRef.Arr();
		const ArrType& matrixValues = matricesRef.Arr();
		if (weights.Size() != original->numIndices || matrixValues.Size() < 1 || matrixValues.Size() > 4096)
			return -1;

		std::vector<MotionForge::MeshSkin::Matrix> matrices(matrixValues.Size());
		std::vector<MotionForge::MeshSkin::Matrix> normalMatrices(matrixValues.Size());
		std::vector<bool> normalValid(matrixValues.Size());
		for (IntType b = 0; b < matrixValues.Size(); ++b)
		{
			const VarType& value = matrixValues.ValueRef(b);
			if (value.IsMatrix())
			{
				for (IntType j = 0; j < 16; ++j)
					matrices[b][j] = value.Mat().matrix.m[j];
			}
			else if (value.IsArray() && value.Arr().Size() == 16)
			{
				for (IntType j = 0; j < 16; ++j)
				{
					if (!value.Arr().ValueRef(j).IsAnyReal())
						return -1;
					matrices[b][j] = value.Arr().RealValue(j);
				}
			}
			else
				return -1;
			if (!validMatrix(matrices[b]))
				return -1;
			normalValid[b] = normalMatrix(matrices[b], normalMatrices[b]);
		}

		// Validate and deform into a temporary result before modifying the visible buffer
		std::vector<Vertex> vertices(original->numIndices);
		std::vector<bool> normalFallback(original->numIndices);
		for (IntType corner = 0; corner < original->numIndices; ++corner)
		{
			const VarType& value = weights.ValueRef(corner);
			if (!value.IsArray() || value.Arr().Size() > 8 || value.Arr().Size() % 2 != 0)
				return -1;
			const ArrType& row = value.Arr();
			std::array<Influence, 4> influences;
			for (IntType i = 0; i < row.Size(); i += 2)
			{
				if (!row.ValueRef(i).IsAnyReal() || !row.ValueRef(i + 1).IsAnyReal())
					return -1;
				const double joint = row.RealValue(i), weight = row.RealValue(i + 1);
				if (!std::isfinite(joint) || joint < 0 || joint >= matrices.size() || std::floor(joint) != joint)
					return -1;
				influences[i / 2] = { static_cast<std::size_t>(joint), weight };
			}
			const uint32_t index = original->indexData.Value(corner);
			if (index >= original->numVertices)
				return -1;
			vertices[corner] = original->vertexData.Value(index);
			Vertex& vertex = vertices[corner];
			Point result;
			if (!deformPosition({ vertex.x, vertex.y, vertex.z }, influences.data(), row.Size() / 2, matrices, result))
				return -1;
			vertex.x = result[0];
			vertex.y = result[1];
			vertex.z = result[2];
			const Point sourceNormal = { (vertex.data1 & 255) / 127.0 - 1,
				((vertex.data1 >> 8) & 255) / 127.0 - 1, ((vertex.data1 >> 16) & 255) / 127.0 - 1 };
			normalFallback[corner] = !deformNormal(sourceNormal, influences.data(), row.Size() / 2,
				normalMatrices, normalValid, result);
			if (!normalFallback[corner])
				vertex.SetNormal(result[0], result[1], result[2]);
		}

		for (IntType corner = 0; corner < original->numIndices; corner += 3)
		{
			Vertex& a = vertices[corner];
			Vertex& b = vertices[corner + 1];
			Vertex& c = vertices[corner + 2];
			const Point p1 = { a.x, a.y, a.z }, p2 = { b.x, b.y, b.z }, p3 = { c.x, c.y, c.z };
			const Point n = normal(p1, p2, p3);
			const Point t = tangent(p1, p2, p3, a.u, a.v, b.u, b.v, c.u, c.v);
			for (IntType i = corner; i < corner + 3; ++i)
			{
				if (normalFallback[i])
					vertices[i].SetNormal(n[0], n[1], n[2]);
				vertices[i].SetTangent(t[0], t[1], t[2]);
			}
		}

		VertexBuffer* target = (buffer >= 0 ? FindVertexBuffer(buffer) : nullptr);
		if (!target)
			target = new VertexBuffer;
		target->batching = original->batching;
		target->numVertices = original->numIndices;
		target->numIndices = original->numIndices;
		if (target->vertexData.Size() != target->numVertices)
			target->vertexData.FreeData();
		if (target->indexData.Size() != target->numIndices)
			target->indexData.FreeData();
		target->vertexData.Alloc(target->numVertices, false);
		target->indexData.Alloc(target->numIndices, false);
		for (IntType i = 0; i < target->numIndices; ++i)
		{
			target->vertexData[i] = vertices[i];
			target->indexData[i] = i;
		}
		// Also updates bounds and invalidates the renderer's batches and raycasting BVH
		target->UpdateBuffers();
		return target->id;
	}

    namespace
    {
        namespace MM=MotionForge::MeshMotion;
        struct MotionMeshSource{
            std::vector<MM::Vec3> positions,normals;
            std::vector<std::array<double,2>> uv;
        };
        MotionMeshSource motionMeshSource(IntType id){
            const auto* buffer=FindVertexBuffer(id);
            MM::check(buffer&&buffer->valid&&buffer->completed&&buffer->numIndices>=3&&
                buffer->numIndices<=MM::CornerLimit&&buffer->numIndices%3==0&&
                buffer->vertexData.Size()>=buffer->numVertices&&buffer->indexData.Size()>=buffer->numIndices,
                "Mesh motion needs a completed triangle buffer with at most 36,000 corners");
            MotionMeshSource out;
            for(IntType i=0;i<buffer->numIndices;i++){
                const auto index=buffer->indexData.Value(i);
                MM::check(index<buffer->numVertices,"Invalid mesh triangle index");
                const auto v=buffer->vertexData.Value(index);
                out.positions.push_back({v.x,v.y,v.z});out.uv.push_back({v.u,v.v});
                out.normals.push_back({(v.data1&255)/127.0-1,((v.data1>>8)&255)/127.0-1,((v.data1>>16)&255)/127.0-1});
            }
            return out;
        }
        ArrType motionPositions(const std::vector<MM::Vec3>& points){
            ArrType result;
            for(auto p:points){result.Append(RealType(p.x));result.Append(RealType(p.y));result.Append(RealType(p.z));}
            return result;
        }
        std::vector<MM::Vec3> readMotionPositions(const VarType& value,std::size_t expected){
            MM::check(value.IsArray()&&value.Arr().Size()==static_cast<IntType>(expected*3),"Mesh pose sample count changed");
            const auto& arr=value.Arr();std::vector<MM::Vec3> out;out.reserve(expected);
            for(IntType i=0;i<arr.Size();i+=3){
                MM::check(arr.ValueRef(i).IsAnyReal()&&arr.ValueRef(i+1).IsAnyReal()&&arr.ValueRef(i+2).IsAnyReal(),"Invalid mesh sample coordinate");
                MM::Vec3 p{arr.RealValue(i),arr.RealValue(i+1),arr.RealValue(i+2)};
                MM::check(MotionForge::Rig::finite(p)&&MotionForge::Rig::norm(p)<=1.6e7,"Nonfinite mesh sample");
                out.push_back(p);
            }
            return out;
        }
    }

    namespace {
        struct LiveMeshEntry{
            IntType source;
            QString payload,colliders;
            double fps,units;
            MM::LiveState solver;
        };
        // Native state is owned by timeline ID and explicitly erased by
        // destroy, geometry rebuild, settings change and failed evaluation.
        std::map<IntType,LiveMeshEntry> liveMeshes;
        QString liveMeshError;
    }
    StringType motionforge_mesh_live_prepare(IntType source,StringType request,RealType fps,RealType units)
    {
        try{
            MM::check(request.QStr().size()<=MM::LiveConfigLimit,"Live mesh settings exceed budget");
            const auto doc=QJsonDocument::fromJson(request.QStr().toUtf8());MM::check(doc.isObject(),"Invalid live settings");
            const auto mesh=motionMeshSource(source);const auto topology=MM::weld(mesh.positions);
            const auto options=MM::options(doc.object(),fps,units);
            MM::LiveState preview(topology,options);
            const MM::Matrix identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            (void)preview.evaluate(topology.rest,identity,{},0);
            return MM::livePayload(doc.object(),MM::fingerprint(mesh.positions,mesh.uv),fps,units);
        }catch(const std::exception& e){return "ERROR: "+QString::fromUtf8(e.what()).left(512);}
    }
    IntType motionforge_mesh_live_collision(IntType source,StringType payload,RealType fps,RealType units)
    {
        try{
            const auto mesh=motionMeshSource(source);
            const auto config=MM::liveConfig(payload.QStr(),MM::fingerprint(mesh.positions,mesh.uv),fps,units);
            return MM::boolean(config,"collision")?1:0;
        }catch(const std::exception& e){liveMeshError=QString::fromUtf8(e.what()).left(160);return -1;}
    }
    StringType motionforge_mesh_live_error(){return liveMeshError;}
    void motionforge_mesh_live_reset(IntType owner)
    {
        liveMeshes.erase(owner);
    }

    StringType motionforge_mesh_motion_setup(IntType source,StringType label,BoolType ground,StringType existing)
    {
        if(App->headless)return "";
        try{
            const auto mesh=motionMeshSource(source);
            const auto topology=MM::weld(mesh.positions);
            MotionForge::Ui::MeshMotionStudio dialog(label.QStr()+QString(" (%1 vertices)").arg(static_cast<int>(topology.rest.size())),ground);
            if(existing.QStr().startsWith("MFL1:"))
                dialog.restoreLive(MM::liveConfig(existing.QStr(),MM::fingerprint(mesh.positions,mesh.uv),30,1));
            return App->ExecDialog(&dialog)==QDialog::Accepted?dialog.config():QString();
        }catch(const std::exception& e){return "ERROR: "+QString::fromUtf8(e.what()).left(512);}
    }

    // Sample the actual current skin buffer, in world coordinates. The
    // immutable source supplies the topology and the posed buffer supplies
    // its deformed positions in exactly the same triangle-corner order.
    ArrType motionforge_mesh_motion_sample(IntType source,IntType posed,VarType transform)
    {
        try{
            const auto original=motionMeshSource(source);
            const auto topology=MM::weld(original.positions);
            const auto visible=posed==source?original:motionMeshSource(posed);
            return motionPositions(MM::sample(topology,visible.positions,readWeightMatrix(transform)));
        }catch(const std::exception&){return {};}
    }

    StringType motionforge_mesh_motion_bake(IntType source,StringType request,VarType samples,VarType transforms,
        IntType start,RealType fps,RealType units)
    {
        try{
            MM::check(request.QStr().size()<=2000000&&samples.IsArray()&&transforms.IsArray(),"Invalid mesh bake request");
            const auto doc=QJsonDocument::fromJson(request.QStr().toUtf8());MM::check(doc.isObject(),"Invalid mesh bake configuration");
            const auto obj=doc.object(),config=obj.value("config").toObject();
            const auto frames=MM::field(config,"frames",1,MM::FrameLimit);
            MM::check(std::floor(frames)==frames&&samples.Arr().Size()==frames+1&&transforms.Arr().Size()==frames+1,
                "Mesh bake frame samples are incomplete");
            const auto mesh=motionMeshSource(source);const auto topology=MM::weld(mesh.positions);
            MM::check(topology.rest.size()*(static_cast<std::size_t>(frames)+1)<=MM::SampleLimit,"Mesh bake exceeds 200,000 vertex/frame samples");
            std::vector<std::vector<MM::Vec3>> positions;std::vector<MM::Matrix> matrices;
            for(IntType i=0;i<samples.Arr().Size();i++){positions.push_back(readMotionPositions(samples.Arr().ValueRef(i),topology.rest.size()));matrices.push_back(readWeightMatrix(transforms.Arr().ValueRef(i)));}
            auto options=MM::options(config,fps,units);
            const auto staticBoxes=MM::boolean(config,"collision")?MM::boxes(obj.value("boxes")):std::vector<MM::Box>{};
            MM::BoxFrames moving;
            if(MM::boolean(config,"collision")&&obj.contains("movingBoxes")){
                const auto rows=obj.value("movingBoxes").toArray();MM::check(rows.size()==frames+1,"Moving collider samples missing");
                for(const auto row:rows)moving.push_back(MM::boxes(row));
            }
            MM::Cache cache;MM::check(start>=0&&start<=10000000,"Invalid mesh bake start");cache.start=static_cast<int>(start);
            cache.frames=MM::bake(topology,options,positions,matrices,staticBoxes,moving);
            return QString::fromLatin1(MM::encode(cache,MM::fingerprint(mesh.positions,mesh.uv)));
        }catch(const std::exception& e){return "ERROR: "+QString::fromUtf8(e.what()).left(512);}
    }

    ArrType motionforge_mesh_motion_decode(IntType source,StringType payload)
    {
        try{
            const auto mesh=motionMeshSource(source);const auto topology=MM::weld(mesh.positions);
            const auto cache=MM::decode(payload.QStr().toLatin1(),MM::fingerprint(mesh.positions,mesh.uv),topology.rest.size());
            ArrType result,mapping,frames;
            for(auto index:topology.corners)mapping.Append(static_cast<IntType>(index));
            for(const auto& frame:cache.frames)frames.Append(motionPositions(frame));
            result.Append(static_cast<IntType>(cache.start));result.Append(static_cast<IntType>(cache.frames.size()));
            result.Append(static_cast<IntType>(topology.rest.size()));result.Append(mapping);result.Append(frames);
            return result;
        }catch(const std::exception&){return {};}
    }

    namespace {
        // Both baked playback and live updates write the exact same native VBO.
        IntType applyMotionVertices(IntType buffer,IntType source,const std::vector<std::size_t>& corners,
                                    const std::vector<MM::Vec3>& positions){
            const auto mesh=motionMeshSource(source);auto* original=FindVertexBuffer(source);
            MM::check(buffer!=source&&corners.size()==static_cast<std::size_t>(original->numIndices)&&
                positions.size()>=3&&positions.size()<=MM::VertexLimit,"Invalid mesh deformation mapping");
            using namespace MotionForge::MeshSkin;
            const auto normalValues=MM::normals(positions,corners,mesh.normals);
            std::vector<Vertex> vertices;vertices.reserve(corners.size());
            for(std::size_t i=0;i<corners.size();i++){
                auto v=original->vertexData.Value(original->indexData.Value(static_cast<IntType>(i)));
                const auto p=positions[corners[i]],n=normalValues[i];v.x=p.x;v.y=p.y;v.z=p.z;v.SetNormal(n.x,n.y,n.z);vertices.push_back(v);
            }
            for(std::size_t i=0;i<vertices.size();i+=3){
                const auto& a=vertices[i];const auto& b=vertices[i+1];const auto& c=vertices[i+2];
                const auto t=tangent({a.x,a.y,a.z},{b.x,b.y,b.z},{c.x,c.y,c.z},a.u,a.v,b.u,b.v,c.u,c.v);
                for(unsigned j=0;j<3;j++)vertices[i+j].SetTangent(t[0],t[1],t[2]);
            }
            // Only modify the per-instance buffer after full validation.
            auto* target=buffer>=0?FindVertexBuffer(buffer):nullptr;
            if(!target)target=new VertexBuffer;
            target->batching=original->batching;target->numVertices=target->numIndices=original->numIndices;
            if(target->vertexData.Size()!=target->numVertices)target->vertexData.FreeData();
            if(target->indexData.Size()!=target->numIndices)target->indexData.FreeData();
            target->vertexData.Alloc(target->numVertices,false);target->indexData.Alloc(target->numIndices,false);
            for(IntType i=0;i<target->numIndices;i++){target->vertexData[i]=vertices[i];target->indexData[i]=i;}
            target->UpdateBuffers();return target->id;
        }
    }

    IntType motionforge_mesh_motion_apply(IntType buffer,IntType source,VarType mapping,VarType first,VarType next,RealType alpha)
    {
        try{
            MM::check(buffer!=source&&mapping.IsArray()&&first.IsArray()&&next.IsArray()&&
                std::isfinite(double(alpha))&&alpha>=0&&alpha<=1,"Invalid mesh deformation request");
            const auto count=first.Arr().Size()/3;
            MM::check(count>=3&&count<=MM::VertexLimit&&mapping.Arr().Size()<=MM::CornerLimit,"Invalid mesh deformation mapping");
            auto positions=readMotionPositions(first,count);const auto following=readMotionPositions(next,count);
            for(std::size_t i=0;i<positions.size();i++)positions[i]=positions[i]*(1-alpha)+following[i]*alpha;
            std::vector<std::size_t> corners;
            for(IntType i=0;i<mapping.Arr().Size();i++){
                const auto& item=mapping.Arr().ValueRef(i);MM::check(item.IsAnyReal(),"Invalid mesh mapping index");
                const auto n=mapping.Arr().RealValue(i);MM::check(std::floor(n)==n&&n>=0&&n<count,"Invalid mesh mapping index");
                corners.push_back(static_cast<std::size_t>(n));
            }
            return applyMotionVertices(buffer,source,corners,positions);
        }catch(const std::exception&){return -1;}
    }

    IntType motionforge_mesh_live_step(IntType owner,IntType buffer,IntType source,IntType posed,
        StringType payload,VarType transform,StringType collisionJson,StringType colliderKey,
        RealType marker,RealType fps,RealType units)
    {
        try{
            MM::check(collisionJson.QStr().size()<=32000&&colliderKey.QStr().size()<=8192,"Live collider request exceeds budget");
            auto found=liveMeshes.find(owner);
            if(found==liveMeshes.end()||found->second.source!=source||found->second.payload!=payload.QStr()||
                found->second.fps!=fps||found->second.units!=units||found->second.colliders!=colliderKey.QStr()){
                liveMeshes.erase(owner);
                MM::check(liveMeshes.size()<32,"Too many active live mesh simulations");
                const auto mesh=motionMeshSource(source);
                const auto config=MM::liveConfig(payload.QStr(),MM::fingerprint(mesh.positions,mesh.uv),fps,units);
                const auto topology=MM::weld(mesh.positions);
                found=liveMeshes.emplace(owner,LiveMeshEntry{source,payload.QStr(),colliderKey.QStr(),
                    double(fps),double(units),MM::LiveState(topology,MM::options(config,fps,units))}).first;
            }
            const auto collisions=QJsonDocument::fromJson(collisionJson.QStr().toUtf8());
            MM::check(collisions.isArray(),"Invalid live collision proxy data");
            const auto& topology=found->second.solver.topology();
            const auto host=readWeightMatrix(transform);
            const auto pose=motionMeshSource(posed);
            const auto points=MM::sample(topology,pose.positions,host);
            const auto local=found->second.solver.evaluate(points,host,MM::boxes(collisions.array()),marker);
            const auto result=applyMotionVertices(buffer,source,topology.corners,local);
            MM::check(result>=0,"Unable to update live deformation buffer");
            liveMeshError.clear();return result;
        }catch(const std::exception& e){liveMeshes.erase(owner);liveMeshError=QString::fromUtf8(e.what()).left(160);return -1;}
    }

	void vertex_end(IntType buffer)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
			vbuf->Complete();
	}

	void vertex_float3(IntType buffer, RealType x, RealType y, RealType z)
	{
		// Do nothing
	}

	void vertex_float4(IntType buffer, RealType x, RealType y, RealType z, RealType w)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
		{
			Vertex& vertex = vbuf->GetCurrentVertex(3);
			
			if (x > 0.0)
				vertex.EnableFlag(Vertex::WAVE_XY);
			
			if (y > 0.0)
				vertex.EnableFlag(Vertex::WAVE_Z);
			
			vertex.SetEmissive(z);

			vertex.SetColorIndex((uint8_t)((IntType)w / 2));

			if (((IntType)w % 2) != 0)
				vertex.EnableFlag(Vertex::SUBSURFACE);
		}
	}

	void vertex_format_add_custom(IntType type, IntType usage)
	{
		// Do nothing
	}

	void vertex_format_add_normal()
	{
		// Do nothing
	}

	void vertex_format_add_position_3d()
	{
		// Do nothing
	}

	void vertex_format_add_texcoord()
	{
		// Do nothing
	}

	void vertex_format_begin()
	{
		// Do nothing
	}

	IntType vertex_format_end()
	{
		// Do nothing
		return 0;
	}

	void vertex_freeze(IntType buffer)
	{
		// Do nothing
	}

	IntType vertex_get_number(IntType buffer)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
			return vbuf->numIndices;
		
		return 0;
	}

	void vertex_normal(IntType buffer, RealType nx, RealType ny, RealType nz)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
			vbuf->GetCurrentVertex(1).SetNormal(nx, ny, nz);
	}

	void vertex_position_3d(IntType buffer, RealType x, RealType y, RealType z)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
		{
			Vertex& vertex = vbuf->GetCurrentVertex(0);
			vertex.x = x;
			vertex.y = y;
			vertex.z = z;
		}
	}

	void vertex_submit(IntType buffer, IntType primitive, IntType texture)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
		{
			App->worldRaycast->AddObject(*vbuf, GFX->matrixM);
			VB->Add(vbuf);
		}
	}

	void vertex_texcoord(IntType buffer, RealType u, RealType v)
	{
		if (VertexBuffer* vbuf = FindVertexBuffer(buffer))
		{
			Vertex& vertex = vbuf->GetCurrentVertex(2);
			vertex.u = u;
			vertex.v = v;
		}
	}

}

