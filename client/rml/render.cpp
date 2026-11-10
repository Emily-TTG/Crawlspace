#include <crawlspace/client/state.hpp>

#include <crawlspace/client/rml/render.hpp>

#include <OgreMeshManager.h>
#include <OgreVertexIndexData.h>
#include <OgreMesh.h>
#include <OgreTechnique.h>
#include <OgreSubMesh.h>
#include <OgreHardwareBufferManager.h>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgreRenderTarget.h>
#include <OgreRenderWindow.h>

#include <boost/uuid/uuid_io.hpp>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <RmlUi/Core/ElementDocument.h>

// NOTE(Emily): Heavily adapted from
//              `Components/Overlay/src/OgreImGuiOverlay.cpp`.

namespace crawlspace::client::rml {
	renderable::renderable() { // NOLINT(*-pro-type-member-init)
		{
			auto& material_manager = Ogre::MaterialManager::getSingleton();

			material = material_manager.create(
					"rmlui/material",
					Ogre::RGN_INTERNAL);

			pass = material->getTechnique(0)->getPass(0);
			pass->setCullingMode(Ogre::CULL_NONE);
			pass->setVertexColourTracking(Ogre::TVC_DIFFUSE);
			pass->setSceneBlendingOperation(Ogre::SBO_ADD);
			pass->setSeparateSceneBlending(
					Ogre::SBF_SOURCE_ALPHA,
					Ogre::SBF_ONE_MINUS_SOURCE_ALPHA,
					Ogre::SBF_ONE,
					Ogre::SBF_ONE_MINUS_SOURCE_ALPHA);

			texture_unit = pass->createTextureUnitState();
			texture_unit->setTextureFiltering(Ogre::TFO_NONE);
			texture_unit->setTextureAddressingMode(Ogre::TAM_CLAMP);

			material->load();
			material->setLightingEnabled(false);
			material->setDepthCheckEnabled(false);
			material->setReceiveShadows(false);
		}

		operation.operationType = Ogre::RenderOperation::OT_TRIANGLE_LIST;
		operation.useIndexes = true;
		operation.useGlobalInstancing = false;
	}

	renderable::~renderable() = default;

	void renderable::update_texel_adjust(const client_state& state) {
		auto& render_system = *state.ogre->getRenderSystem();
		const auto& render_target = *state.render_window;

		const float offset_x = render_system.getHorizontalTexelOffset();
		const float offset_y = render_system.getVerticalTexelOffset();

		const float left = offset_x;
		const float right =
				static_cast<float>(render_target.getWidth()) + offset_x;

		const float top = offset_y;
		const float bottom =
				static_cast<float>(render_target.getHeight()) + offset_y;

		texel_adjust = glm::mat4(
				2.0f / (right - left),  0.0f                 ,  0.0f, (left + right) / (left - right),
				0.0f                 , -2.0f / (bottom - top),  0.0f, (top + bottom) / (bottom - top),
				0.0f                 ,  0.0f                 , -1.0f, 0.0f                           ,
				0.0f                 ,  0.0f                 ,  0.0f, 1.0f                           );
	}

	void renderable::compute_transform(const glm::mat4& view_projection) {
		computed = view_projection *
				glm::translate(glm::mat4{}, glm::vec3(translation, 0.0f)) *
				transform *
				texel_adjust;
	}

	void renderable::set_translation(const glm::vec2& value) {
		translation = value;
	}

	void renderable::set_transform(const glm::mat4& value) {
		transform = value;
	}

	void renderable::set_data(const render_data& data) {
		operation.vertexData = data.vertex_data.get();
		operation.indexData = data.index_data.get();
	}

	void renderable::set_texture(const Ogre::TexturePtr& texture) const {
		texture_unit->setTexture(texture);
	}

	Ogre::Pass* renderable::get_pass() const {
		return pass;
	}

	const Ogre::MaterialPtr& renderable::getMaterial() const {
		return material;
	}

	void renderable::getRenderOperation(Ogre::RenderOperation& out) {
		out = operation;
	}

	void renderable::getWorldTransforms(Ogre::Matrix4* out) const {
		*out = std::bit_cast<Ogre::Matrix4>(computed);
	}

	Ogre::Real renderable::getSquaredViewDepth(const Ogre::Camera*) const {
		return 0.0f;
	}

	const Ogre::LightList& renderable::getLights() const {
		static Ogre::LightList lights{};
		return lights;
	}

	render_interface::render_interface(
			const std::shared_ptr<spdlog::logger>& logger,
			client_state& state) :
			logger(logger),
			state(state),
			view_projection(glm::ortho(
					0.0f,
					static_cast<float>(state.display.get_dimension().x),
					static_cast<float>(state.display.get_dimension().y),
					0.0f)),
			scissor_enabled(false),
			document{} {}

	render_interface::~render_interface() = default;

	void render_interface::set_document(Rml::ElementDocument* value) {
		document = value;
	}

	void render_interface::postRenderTargetUpdate(
			const Ogre::RenderTargetEvent&) {

		if(!document) return;

		renderable.update_texel_adjust(state);
		document->Show();
	}

	Rml::CompiledGeometryHandle render_interface::CompileGeometry(
			const Rml::Span<const Rml::Vertex> vertices,
			const Rml::Span<const int> indices) {

		auto data = new render_data{
				.vertex_data = std::make_unique<Ogre::VertexData>(),
				.index_data = std::make_unique<Ogre::IndexData>()
		};

		const auto& vertex_data = data->vertex_data;
		const auto& index_data = data->index_data;

		vertex_data->vertexCount = vertices.size();

		Ogre::VertexDeclaration* declaration = vertex_data->vertexDeclaration;

		declaration->addElement(
				0,
				offsetof(Rml::Vertex, position),
				Ogre::VET_FLOAT2,
				Ogre::VES_POSITION);

		declaration->addElement(
				0,
				offsetof(Rml::Vertex, colour),
				Ogre::VET_UBYTE4,
				Ogre::VES_COLOUR);

		declaration->addElement(
				0,
				offsetof(Rml::Vertex, tex_coord),
				Ogre::VET_FLOAT2,
				Ogre::VES_TEXTURE_COORDINATES, 0);

		Ogre::VertexBufferBinding* binding = vertex_data->vertexBufferBinding;

		auto& buffer_manager = Ogre::HardwareBufferManager::getSingleton();

		const Ogre::HardwareVertexBufferPtr vertex_buffer =
				buffer_manager.createVertexBuffer(
						sizeof(Rml::Vertex),
						vertices.size(),
						Ogre::HBU_GPU_ONLY);

		const auto vertex_bytes = std::as_bytes(std::span{ vertices });
		vertex_buffer->writeData(
				0,
				vertex_bytes.size_bytes(),
				vertex_bytes.data(),
				true);

		binding->setBinding(0, vertex_buffer);

		const Ogre::HardwareIndexBufferPtr index_buffer =
				buffer_manager.createIndexBuffer(
						Ogre::HardwareIndexBuffer::IT_32BIT,
						indices.size(),
						Ogre::HBU_GPU_ONLY);

		const auto index_bytes = std::as_bytes(std::span{ indices });
		index_buffer->writeData(
				0,
				index_bytes.size_bytes(),
				index_bytes.data(),
				true);

		index_data->indexBuffer = index_buffer;
		index_data->indexCount = indices.size();
		index_data->indexStart = 0;

		return reinterpret_cast<Rml::CompiledGeometryHandle>(data);
	}

	void render_interface::RenderGeometry(
			const Rml::CompiledGeometryHandle handle,
			const Rml::Vector2f translation,
			const Rml::TextureHandle texture) {

		if(!texture) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"untextured RmlUI render not yet handled");

			return;
		}

		renderable.set_data(*reinterpret_cast<render_data*>(handle));
		renderable.set_texture(textures.find(texture)->second);

		renderable.set_translation(std::bit_cast<glm::vec2>(translation));
		renderable.compute_transform(view_projection);

		state.ogre->getRenderSystem()->setScissorTest(
				scissor_enabled,
				{
						scissor_region.Left(),
						scissor_region.Top(),
						scissor_region.Right(),
						scissor_region.Bottom()
				});

		state.scene_manager->_injectRenderWithPass(
				renderable.get_pass(),
				&renderable,
				false,
				false);
	}

	void render_interface::ReleaseGeometry(
			const Rml::CompiledGeometryHandle handle) {

		delete reinterpret_cast<render_data*>(handle);
	}

	Rml::TextureHandle render_interface::LoadTexture(
			Rml::Vector2i&,
			const Rml::String&) {

		// TODO(Emily): Plumb into VFS.
		return 0;
	}

	Rml::TextureHandle render_interface::GenerateTexture(
			const Rml::Span<const Rml::byte> data,
			const Rml::Vector2i dimension) {

		const auto texture_manager = state.ogre->getTextureManager();

		const Ogre::TexturePtr texture = texture_manager->createManual(
				"rmlui/tex-" +
						boost::uuids::to_string(state.common.uuid_generator()),
				"rmlui",
				Ogre::TEX_TYPE_2D,
				dimension.x,
				dimension.y,
				1,
				0,
				Ogre::PixelFormat::PF_R8G8B8A8,
				Ogre::HBU_GPU_ONLY);

		const Ogre::HardwarePixelBufferPtr buffer = texture->getBuffer();
		const auto bytes = std::as_bytes(std::span{ data });
		buffer->writeData(0, bytes.size_bytes(), bytes.data(), true);

		texture->load();

		const auto handle = reinterpret_cast<Rml::TextureHandle>(
				texture.get());

		textures.emplace(handle, texture);
		return handle;
	}

	void render_interface::ReleaseTexture(const Rml::TextureHandle handle) {
		textures.erase(textures.find(handle));
	}

	void render_interface::EnableScissorRegion(const bool enabled) {
		scissor_enabled = enabled;
	}

	void render_interface::SetScissorRegion(const Rml::Rectanglei region) {
		scissor_region = region;
	}
}
