#pragma once

#include <RmlUi/Core/RenderInterface.h>

#include <OgrePrerequisites.h>
#include <OgreSharedPtr.h>
#include <OgreRenderable.h>
#include <OgreRenderOperation.h>
#include <OgreRenderTargetListener.h>

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

namespace Ogre {
	class Root;
}

namespace Rml {
	class ElementDocument;
}

namespace crawlspace::client {
	struct client_state;
	class display;
}

namespace crawlspace::client::rml {
	struct render_data {
		std::unique_ptr<Ogre::VertexData> vertex_data;
		std::unique_ptr<Ogre::IndexData> index_data;
	};

	class renderable final : Ogre::Renderable {
		friend class render_interface;

	private:
		Ogre::MaterialPtr material;
		Ogre::TextureUnitState* texture_unit;
		Ogre::Pass* pass;
		Ogre::RenderOperation operation;

		glm::mat4 texel_adjust;
		glm::vec2 translation;
		glm::mat4 transform;

		glm::mat4 computed;

	public:
		renderable();
		~renderable() override;

	private:
		void update_texel_adjust(const client_state&);
		void compute_transform(const glm::mat4&);

		void set_translation(const glm::vec2&);
		void set_transform(const glm::mat4&);

		void set_data(const render_data&);
		void set_texture(const Ogre::TexturePtr&) const;

		[[nodiscard]]
		Ogre::Pass* get_pass() const;

	public:
		[[nodiscard]]
		const Ogre::MaterialPtr& getMaterial() const override;

		void getRenderOperation(Ogre::RenderOperation&) override;
		void getWorldTransforms(Ogre::Matrix4*) const override;

		[[nodiscard]]
		Ogre::Real getSquaredViewDepth(const Ogre::Camera*) const override;

		[[nodiscard]]
		const Ogre::LightList& getLights() const override;
	};

	class render_interface final :
			public Rml::RenderInterface,
			public Ogre::RenderTargetListener {

	private:
		std::shared_ptr<spdlog::logger> logger;

		client_state& state;

		renderable renderable;

		boost::unordered::unordered_flat_map<
				Rml::TextureHandle,
				Ogre::TexturePtr> textures;

		glm::mat4 view_projection;

		bool scissor_enabled;
		Rml::Rectanglei scissor_region;

		Rml::ElementDocument* document;

	public:
		render_interface(
				const std::shared_ptr<spdlog::logger>&,
				client_state&);

		~render_interface() override;

	public:
		void set_document(Rml::ElementDocument*);

	public:
		void postRenderTargetUpdate(const Ogre::RenderTargetEvent&) override;

	public:
		Rml::CompiledGeometryHandle CompileGeometry(
				Rml::Span<const Rml::Vertex>,
				Rml::Span<const int>) override;

		void RenderGeometry(
				Rml::CompiledGeometryHandle,
				Rml::Vector2f,
				Rml::TextureHandle) override;

		void ReleaseGeometry(Rml::CompiledGeometryHandle) override;

		Rml::TextureHandle LoadTexture(
				Rml::Vector2i&,
				const Rml::String&) override;

		Rml::TextureHandle GenerateTexture(
				Rml::Span<const Rml::byte>,
				Rml::Vector2i) override;

		void ReleaseTexture(Rml::TextureHandle) override;

		void EnableScissorRegion(bool) override;
		void SetScissorRegion(Rml::Rectanglei) override;

		// TODO(Emily): Only the basics are implemented at the moment.
		/*
		void EnableClipMask(bool) override;
		void RenderToClipMask(
				Rml::ClipMaskOperation,
				Rml::CompiledGeometryHandle,
				Rml::Vector2f) override;

		void SetTransform(const Rml::Matrix4f*) override;

		Rml::LayerHandle PushLayer() override;
		void CompositeLayers(
				Rml::LayerHandle,
				Rml::LayerHandle,
				Rml::BlendMode,
				Rml::Span<const Rml::CompiledFilterHandle>) override;

		void PopLayer() override;

		Rml::TextureHandle SaveLayerAsTexture() override;
		Rml::CompiledFilterHandle SaveLayerAsMaskImage() override;

		Rml::CompiledFilterHandle CompileFilter(
				const Rml::String&,
				const Rml::Dictionary&) override;

		void ReleaseFilter(Rml::CompiledFilterHandle) override;

		Rml::CompiledShaderHandle CompileShader(
				const Rml::String&,
				const Rml::Dictionary&) override;

		void RenderShader(
				Rml::CompiledShaderHandle,
				Rml::CompiledGeometryHandle,
				Rml::Vector2f,
				Rml::TextureHandle) override;

		void ReleaseShader(Rml::CompiledShaderHandle) override;
		*/
	};
}
