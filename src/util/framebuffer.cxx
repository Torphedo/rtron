#include "framebuffer.hxx"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <common/logging.h>

void framebuffer::bind() const noexcept {
    if (initialized) {
        glViewport(0, 0, width, height);
        glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
    }
}

void framebuffer::unbind() const noexcept {
    if (initialized) {
        const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, mode->width, mode->height);
    }
}

bool framebuffer::setup(u16 new_width, u16 new_height, bool use_color, bool use_depth_stencil) noexcept {
    // Setup the OpenGL objects we'll need
    glCreateFramebuffers(1, &fbo);
    if (fbo == 0) {
        LOG_MSG(error, "Failed to setup framebuffer object for viewport!\n");
        return false;
    }

    if (use_color) {
        glCreateTextures(GL_TEXTURE_2D, 1, &color_tex);
    }
    glCreateTextures(GL_TEXTURE_2D, 1, &depth_tex);
    if ((use_color && color_tex == 0) || depth_tex == 0) {
        if (color_tex != 0) {
            glDeleteTextures(1, &this->color_tex);
        }
        if (depth_tex != 0) {
            glDeleteTextures(1, &this->depth_tex);
        }
        glDeleteFramebuffers(1, &fbo); // Clean up
        LOG_MSG(error, "Failed to setup framebuffer backing texture for viewport!\n");
        return false;
    }

    if (use_color) {
        // Setup backing color texture for framebuffer
        glTextureStorage2D(color_tex, 1, GL_RGBA8, new_width, new_height);
        // We only really care about the downscale filter
        glTextureParameteri(color_tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        // Actually attach texture to the framebuffer
        glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, color_tex, 0);
    }

    if (use_depth_stencil) {
        // Setup backing depth texture for framebuffer
        glTextureStorage2D(depth_tex, 1, GL_DEPTH24_STENCIL8, new_width, new_height);
        // Disable mipmaps
        glTextureParameteri(depth_tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(depth_tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTextureParameteri(depth_tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTextureParameteri(depth_tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float bordercolor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTextureParameterfv(depth_tex, GL_TEXTURE_BORDER_COLOR, bordercolor);

        // Actually attach texture to the framebuffer
        glNamedFramebufferTexture(fbo, GL_DEPTH_STENCIL_ATTACHMENT, depth_tex, 0);

        // Enable depth testing for this framebuffer since we set up a depth buffer
        glEnable(GL_DEPTH_TEST);
    }

    if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        // uh oh...
        LOG_MSG(warning, "Failed to setup a complete framebuffer!\n");
    } else {
        // execute victory dance
        // This should always succeed, we don't bother printing
        initialized = true;
    }

    if (initialized) {
        width = new_width;
        height = new_height;
    }

    return initialized;
}

void framebuffer::destroy() noexcept {
    glDeleteFramebuffers(1, &fbo);
    if (color_tex) {
        glDeleteTextures(1, &color_tex);
    }
    glDeleteTextures(1, &depth_tex);
}

void framebuffer::clearColor(glm::vec3 color) const noexcept {
    glClearNamedFramebufferfv(fbo, GL_COLOR, 0, &color.r);
}

void framebuffer::clearDepth(float value) const noexcept {
    glClearNamedFramebufferfv(fbo, GL_DEPTH, 0, &value);
}

void framebuffer::set_wireframe(bool state) const noexcept {
    const int setting = state ? GL_LINE : GL_FILL;
    glPolygonMode(GL_FRONT_AND_BACK, setting);
}

void framebuffer::set_backface_cull(bool state) const noexcept {
    if (state) {
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }
}
