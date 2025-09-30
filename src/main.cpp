#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <thread>
#include <chrono>
#include <memory>
#include <fstream>
#include <optional>
#include <chrono>
#include <thread>

#include <unistd.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <../include/tiny_obj_loader.h>
#undef TINYOBJLOADER_IMPLEMENTATION
#include <../include/glad/glad.h>
#define STB_IMAGE_IMPLEMENTATION
#include <../include/stb_image.h>
#include <GLFW/glfw3.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/vec4.hpp>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/ext/matrix_transform.hpp>
#define IMGUI_IMPL_OPENGL_LOADER_GLAD
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <json.hpp>




#include <logger.hpp>
#include <common.hpp>
#include <shader.hpp>
#include <engine2D.hpp>
#include <texture.hpp>
#include <mesh.hpp>
#include <meshinstance.hpp>
#include <primitivegen.hpp>
#include <uniformbuffer.hpp>
#include <camera.hpp>
#include <framebuffer.hpp>
#include <resourceman.hpp>



#define WIDTH 1920
#define HEIGHT 1080

GLFWwindow *win = nullptr;
std::fstream glog("g.log", std::ios::out | std::ios::trunc);
std::fstream flog("f.log", flog.trunc | flog.out);

Rend::RMan::Texture tex_man;

std::vector<float> quad{
			//Pos, UV
			-1.0f, -1.0f, 0.0f, 0.0f,
			1.0f, -1.0f, 1.0f, 0.0f,
			1.0f, 1.0f, 1.0f, 1.0f,
			1.0f, 1.0f, 1.0f, 1.0f,
			-1.0f, 1.0f, 0.0f, 1.0f,
			-1.0f, -1.0f, 0.0f, 0.0f,
};

std::vector<float> quad2{
			 -1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
			 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
			 -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
			 -1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
			 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
			 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f
};

std::vector<float> skyboxVertices = {
    // positions          
    -1.0f,  1.0f, -1.0f,
    -1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,

    -1.0f, -1.0f,  1.0f,
    -1.0f, -1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f,  1.0f,
    -1.0f, -1.0f,  1.0f,

     1.0f, -1.0f, -1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,

    -1.0f, -1.0f,  1.0f,
    -1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
    -1.0f, -1.0f,  1.0f,

    -1.0f,  1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
    -1.0f,  1.0f,  1.0f,
    -1.0f,  1.0f, -1.0f,

    -1.0f, -1.0f, -1.0f,
    -1.0f, -1.0f,  1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
    -1.0f, -1.0f,  1.0f,
     1.0f, -1.0f,  1.0f
};

const engine_globals eGlobals = {
			   WIDTH, HEIGHT
};




std::string to_string(const glm::vec3& a) {
  return std::string("<") + std::to_string(a.x) + "," + std::to_string(a.y) + "," + std::to_string(a.z) + ">"; 
}

std::string to_string(const glm::vec4& a) {
  return std::string("<") + std::to_string(a.x) + "," + std::to_string(a.y) + "," + std::to_string(a.z) +
    "," + std::to_string(a.w) + ">"; 
}


logger::logger mlog(std::cout);

typedef void  (APIENTRY *DEBUGCALLBACK)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);

void  APIENTRY debugCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
			     GLsizei length, const GLchar* message, const void* userParam)
{
  //mlog << std::make_pair<logger::pri, std::string>( logger::pri::DEB, std::string("<From OpenGL> ") + message );
  glog << std::string("<From OpenGL> ") + message << std::endl;

}

struct Renderable{
	virtual void draw() = 0;
	virtual void tick() = 0;
};

struct Sponza{
	Rend::Shader _v;
	Rend::Shader _f;
	Rend::ShaderProgram sprog;
	Rend::Mesh<basic_mat, void (*)(basic_mat&, 
			tinyobj::material_t&, const std::string&)> mesh;
	Rend::MeshInstance<basic_mat, void(*)(basic_mat&,
			tinyobj::material_t&, const std::string&)> mesh_inst;
	Sponza():
		_v("./shaders/sponza_v.spv", GL_VERTEX_SHADER),
		_f("./shaders/sponza_f.spv", GL_FRAGMENT_SHADER)
	{
		setup();
	}
	void setup() {
		// Load in shader
		sprog = Rend::ShaderProgram({_v, _f});
		sprog.use_program();
		auto fn_mat = [](basic_mat& m, tinyobj::material_t& m_t, const std::string& base_dir) -> void {
			bool ambient_exists = !m_t.ambient_texname.empty();
			bool diffuse_exists = !m_t.diffuse_texname.empty();
			bool specular_exists = !m_t.specular_texname.empty();
			bool normal_exists = !m_t.normal_texname.empty();
			float ambient_existsf = ambient_exists ? 1.0f : 0.0f;
			float diffuse_existsf = diffuse_exists ? 1.0f : 0.0f;
			float specular_existsf = specular_exists ? 1.0f : 0.0f;
			m.mat_ubo.ambient_c = {m_t.ambient[0],m_t.ambient[1],m_t.ambient[2], ambient_existsf};
			m.mat_ubo.diffuse_c = {m_t.diffuse[0],m_t.diffuse[1],m_t.diffuse[2], diffuse_existsf};
			m.mat_ubo.specular_c = {m_t.specular[0],m_t.specular[1],m_t.specular[2], specular_existsf};
			m.mat_ubo.bitmap = glm::uvec4(0);
			m.mat_ubo.bitmap[0] = normal_exists ? 1 : 0;
			glGenBuffers(1, &m.ubo);
			glBindBuffer(GL_UNIFORM_BUFFER, m.ubo);
			glBufferData(GL_UNIFORM_BUFFER, sizeof(m.mat_ubo), &m.mat_ubo, GL_STREAM_DRAW);
			glBindBuffer(GL_UNIFORM_BUFFER, 0);
			if(ambient_exists) {
				std::string tex_name = m_t.ambient_texname;
				std::replace(tex_name.begin(), tex_name.end(), '\\', '/');

				m.ambient_t = tex_man.add_texture(base_dir + tex_name, GL_RGBA);
			}
			else {
				m.ambient_t = -1;
			}
			if(diffuse_exists) {
				std::string tex_name = m_t.diffuse_texname;
				std::replace(tex_name.begin(), tex_name.end(), '\\', '/');
				m.diffuse_t =tex_man.add_texture(base_dir + tex_name, GL_RGBA);
			}
			else {
				m.diffuse_t = -1;
			}

			if(specular_exists) {
				std::string tex_name = m_t.specular_texname;
				std::replace(tex_name.begin(), tex_name.end(), '\\', '/');
				m.specular_t = tex_man.add_texture(base_dir + tex_name, GL_RGBA);
			}
			else {
				m.specular_t = -1;
			}

			if(normal_exists) {
				std::string tex_name = m_t.normal_texname;
				std::replace(tex_name.begin(), tex_name.end(), '\\', '/');
				m.normal_t = tex_man.add_texture(base_dir + tex_name, GL_RGBA);
				flog << "Found normal map!";
			}
			else {
				m.normal_t = -1;
			}

		};
		mesh = Rend::Mesh<basic_mat, void (*)(basic_mat&, tinyobj::material_t&, const std::string&)>
			("assets/sponza/sponza.obj", "assets/sponza/", fn_mat);
		flog << "Regarding Sponza:\n"
			<< "Materials: " << mesh.mats.size() << std::endl;
		for(const auto& i : mesh.mats) {
			flog << "Material Info =>\n"
				<< "Ambient Color: " << to_string(i.mat_ubo.ambient_c) << "\n" 
				<< "Diffuse Color: " << to_string(i.mat_ubo.diffuse_c) << "\n"
				<< "Specular Color: " << to_string(i.mat_ubo.specular_c) << "\n"
				<< "Ambient Texture: " << (i.ambient_t >= 0 ?
						tex_man.texture_names[i.ambient_t]
						: "None") << "\n"
				<< "Diffuse Texture: " << (i.diffuse_t >= 0 ?
						tex_man.texture_names[i.diffuse_t]
						: "None") << "\n"
				<< "Specular Texture: " << (i.specular_t >= 0 ?
						tex_man.texture_names[i.specular_t]
						: "None") << std::endl;
		}
		for(const auto&[mat_id, i, len] : mesh.mat_tuples) {
			flog << "------\n"
				<< "MAT ID: " << mat_id << "\n"
				<< "I: " << i << "\n"
				<< "LEN: " << len << "\n"
				<< "------" << std::endl;
		}
		mesh_inst.mesh_ptr = &mesh;
	}

	void draw() {
      sprog.use_program();
      mesh_inst.ubo.bind(6);
      glBindVertexArray(mesh.vao);
      for (auto &[mat_i, i, len] : mesh.mat_tuples) {
		mesh.mats[mat_i]	
        if (mesh.mats[mat_i].ambient_t >= 0)
          tex_man.get( mesh.mats[mat_i].ambient_t ).bind(0);
        if (mesh.mats[mat_i].diffuse_t >= 0)
          tex_man.get( mesh.mats[mat_i].diffuse_t ).bind(1);
        if (mesh.mats[mat_i].specular_t >= 0)
          tex_man.get( mesh.mats[mat_i].specular_t ).bind(2);
        if (mesh.mats[mat_i].normal_t >= 0) {
          tex_man.get( mesh.mats[mat_i].normal_t ).bind(3);
        }
        glBindBufferBase(GL_UNIFORM_BUFFER, 3, mesh.mats[mat_i].ubo);
        glDrawArrays(GL_TRIANGLES, 3 * i, len * 3);
      }
	}
};



float cube_vertices[] = {
    // positions          // normals           // texture coords
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,   0.0f, 0.0f,

    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
};



struct PBRModel{
	Rend::Shader _v;
	Rend::Shader _f;
	Rend::ShaderProgram sprog;
	float* vertices;
	GLuint vbo, vao;
	glm::vec3 position;
	glm::vec3 scale;
	glm::quat rotation;
	glm::mat4 model;
	uniform_buffer_3d mvp_buf;
	GLuint mvp_buf_ubo;
	// Material props
	glm::vec4 properties[2]; // 0 => Roughness
	GLuint prop_ubo;
	unsigned int sphereVAO;
	unsigned int indexCount;
	PBRModel(std::string _vs = "./shaders/default_pbr_v.spv", std::string _fs = "./shaders/default_pbr_f.spv") : _v(_vs, GL_VERTEX_SHADER),
	_f(_fs, GL_FRAGMENT_SHADER), sprog({_v, _f}),
	vertices(cube_vertices), model(1.0f), rotation(glm::cos(0.0f), glm::vec3(0.0f)), position(0.0f), scale(1.0f),
	sphereVAO(0), indexCount(0)
	{
		// Geometry
		glGenBuffers(1, &vbo);
		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 8 * 36, cube_vertices,
				GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		model = glm::mat4(1.0f);
		model = glm::scale(glm::mat4(1.0f), scale) * model;
		model = glm::toMat4(rotation) * model;
		model = glm::translate(glm::mat4(1.0f), position) * model;
		// Sphere setup
		setup_sphere();
		// Material constants
		glGenBuffers(1, &prop_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, prop_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(float) * 4 * 2, &properties[0][0], GL_DYNAMIC_READ);
		glBindBufferBase(GL_UNIFORM_BUFFER, 7, prop_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}

	void tick(glm::mat4& perspectiveM, glm::mat4& viewM) {
		model = glm::mat4(1.0f);
		model = glm::scale(glm::mat4(1.0f), scale) * model;
		model = glm::toMat4(rotation) * model;
		model = glm::translate(glm::mat4(1.0f), position) * model;
		mvp_buf.mvp = perspectiveM * viewM * model;
		mvp_buf.model = model;
		mvp_buf.normalM = glm::mat4(1.0f);
		mvp_buf.texcoord_offset = glm::vec4(0.0f);
		glGenBuffers(1, &mvp_buf_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, mvp_buf_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_buffer_3d), &mvp_buf, GL_DYNAMIC_READ);
		glBindBufferBase(GL_UNIFORM_BUFFER, 6, mvp_buf_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, prop_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(float) * 4 * 2, &properties[0][0], GL_DYNAMIC_READ);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}

	void setup_sphere() {
		glGenVertexArrays(1, &sphereVAO);

		unsigned int vbo, ebo;
		glGenBuffers(1, &vbo);
		glGenBuffers(1, &ebo);

		std::vector<glm::vec3> positions;
		std::vector<glm::vec2> uv;
		std::vector<glm::vec3> normals;
		std::vector<unsigned int> indices;

		const unsigned int X_SEGMENTS = 64;
		const unsigned int Y_SEGMENTS = 64;
		const float PI = 3.14159265359f;
		for (unsigned int x = 0; x <= X_SEGMENTS; ++x)
		{
			for (unsigned int y = 0; y <= Y_SEGMENTS; ++y)
			{
				float xSegment = (float)x / (float)X_SEGMENTS;
				float ySegment = (float)y / (float)Y_SEGMENTS;
				float xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
				float yPos = std::cos(ySegment * PI);
				float zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);

				positions.push_back(glm::vec3(xPos, yPos, zPos));
				uv.push_back(glm::vec2(xSegment, ySegment));
				normals.push_back(glm::vec3(xPos, yPos, zPos));
			}
		}

		bool oddRow = false;
		for (unsigned int y = 0; y < Y_SEGMENTS; ++y)
		{
			if (!oddRow) // even rows: y == 0, y == 2; and so on
			{
				for (unsigned int x = 0; x <= X_SEGMENTS; ++x)
				{
					indices.push_back(y       * (X_SEGMENTS + 1) + x);
					indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
				}
			}
			else
			{
				for (int x = X_SEGMENTS; x >= 0; --x)
				{
					indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
					indices.push_back(y       * (X_SEGMENTS + 1) + x);
				}
			}
			oddRow = !oddRow;
		}
		indexCount = static_cast<unsigned int>(indices.size());

		std::vector<float> data;
		for (unsigned int i = 0; i < positions.size(); ++i)
		{
			data.push_back(positions[i].x);
			data.push_back(positions[i].y);
			data.push_back(positions[i].z);           
			if (normals.size() > 0)
			{
				data.push_back(normals[i].x);
				data.push_back(normals[i].y);
				data.push_back(normals[i].z);
			}
			if (uv.size() > 0)
			{
				data.push_back(uv[i].x);
				data.push_back(uv[i].y);
			}
		}
		glBindVertexArray(sphereVAO);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), &data[0], GL_STATIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
		unsigned int stride = (3 + 2 + 3) * sizeof(float);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
		glEnableVertexAttribArray(1);        
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));        
	}


	void draw() {
		//glBindBuffer(GL_ARRAY_BUFFER);
		sprog.use_program();
		glBindVertexArray(sphereVAO);
		glDrawElements(GL_TRIANGLE_STRIP, indexCount, GL_UNSIGNED_INT, 0);
		//glBindVertexArray(vao);
		//glDisable(GL_CULL_FACE);
		//glDrawArrays(GL_TRIANGLES, 0, 36);
		//glDisable(GL_CULL_FACE);
	}
};

struct PBRModelTextured : public PBRModel {
	GLuint textures[4];
	PBRModelTextured() : PBRModel("./shaders/textured_pbr_v.spv", "./shaders/textured_pbr_f.spv") {
		// Get textures
		const int ALBEDO = 0, METALLIC = 1, ROUGH = 2, NORMAL = 3;
		std::string texture_paths[] = {"./assets/materials/streaky-metal1-ue/streaky-metal1_albedo.png",
		"./assets/materials/streaky-metal1-ue/streaky-metal1_metallic.png",
		"./assets/materials/streaky-metal1-ue/streaky-metal1_roughness.png",
		"./assets/materials/streaky-metal1-ue/streaky-metal1_normal-dx.png"};
		//std::string texture_paths[] = {
		//	"./assets/materials/rock-wall-mortar-ue/rock-wall-mortar_albedo.png",
		//	"./assets/materials/rock-wall-mortar-ue/rock-wall-mortar_metallic.png",
		//	"./assets/materials/rock-wall-mortar-ue/rock-wall-mortar_roughness.png",
		//	"./assets/materials/rock-wall-mortar-ue/rock-wall-mortar_normal-dx.png",
		//};
		unsigned char* texture_data[4];
		int tw[4], th[4], tn[4];
		for(int i = 0; i < 4; i++) {
			texture_data[i] = stbi_load(texture_paths[i].data(), tw + i, th + i, tn + i, 0);
			if(!texture_data[i])
				err("Unable to load texture!");
			mlog << "Texture: " << texture_paths[i] << "\n"
				<< "Tw: " << tw[i] << ", Th: " << th[i] << ", Tn: " << tn[i];
		}
		glGenTextures(4, (GLuint*)&textures);
		for(int i = 0; i < 4; i++) {
			GLuint image_format = GL_RGB; if(tn[i] > 3) image_format = GL_RGBA;
			glActiveTexture(GL_TEXTURE0 + i);
			glBindTexture(GL_TEXTURE_2D, textures[i]);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, tw[i], th[i], 0, image_format, GL_UNSIGNED_BYTE, texture_data[i]);
			glGenerateMipmap(GL_TEXTURE_2D);
			stbi_image_free(texture_data[i]);
			glBindTexture(GL_TEXTURE_2D, 0);
		}
	}

	void tick(glm::mat4& perspectiveM, glm::mat4& viewM) {
		model = glm::mat4(1.0f);
		model = glm::scale(glm::mat4(1.0f), scale) * model;
		model = glm::toMat4(rotation) * model;
		model = glm::translate(glm::mat4(1.0f), position) * model;
		mvp_buf.mvp = perspectiveM * viewM * model;
		mvp_buf.model = model;
		mvp_buf.normalM = glm::mat4(1.0f);
		mvp_buf.texcoord_offset = glm::vec4(0.0f);
		glGenBuffers(1, &mvp_buf_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, mvp_buf_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_buffer_3d), &mvp_buf, GL_DYNAMIC_READ);
		glBindBufferBase(GL_UNIFORM_BUFFER, 6, mvp_buf_ubo);
		for(int i = 0; i < 4; i++) {
			glActiveTexture(GL_TEXTURE0 + i);
			glBindTexture(GL_TEXTURE_2D, textures[i]);
		}
	}
};

//struct ReflectivePlane : public Renderable{
//	Rend::Shader _v;
//	Rend::Shader _f;
//	Rend::ShaderProgram sprog;
//	float* vertices;
//	GLuint vbo, vao;
//	glm::vec3 position;
//	glm::vec3 scale;
//	glm::quat rotation;
//	glm::mat4 model;
//	uniform_buffer_3d mvp_buf;
//	GLuint mvp_buf_ubo;
//	ReflectivePlane() :
//	{
//	}
//};

static void setup() {
  flog.rdbuf()->pubsetbuf(0,0);
  //glog.rdbuf()->pubsetbuf(0,0);
  stbi_set_flip_vertically_on_load(true);
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
  win = glfwCreateWindow(WIDTH, HEIGHT, "OGL", nullptr, nullptr);
  if (!win) {
    std::cerr << "Unable to initialize window";
    std::exit(-1);
  }
  //glfwSwapInterval(1);
  glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  if(!glfwRawMouseMotionSupported())
    mlog << std::make_pair<logger::pri, std::string>(logger::pri::ERR,
						     std::string("Raw Mouse Motion Not Supported!"));
  glfwSetInputMode(win, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

  
  mlog << "Initialized Window" << "Initializing GLAD";
  glfwMakeContextCurrent(win);
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cerr << "Unable to initialize glad!";
    std::exit(-1);
  }
  mlog << "Initialized GLAD";
  glEnable(GL_PROGRAM_POINT_SIZE);
  glEnable(GL_DEPTH_TEST);
  //glEnable(GL_STENCIL_TEST);
  glEnable(GL_CULL_FACE);
  glEnable(GL_DEBUG_OUTPUT);
  glEnable(GL_BLEND);
  //glEnable(GL_FRAMEBUFFER_SRGB);
  glDebugMessageCallback(debugCallback, nullptr);
  glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, NULL, GL_TRUE);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthFunc(GL_LEQUAL);
  glViewport(0, 0, WIDTH, HEIGHT);
}

int main(void) {
  setup();
  flog << "Maximum Uniform Buffer Size: " << GL_MAX_UNIFORM_BLOCK_SIZE << std::endl;
 int tw = 0, th = 0, tn = 0;
  unsigned char* td = stbi_load("assets/woodfloor.png", &tw, &th, &tn, 0);
  if(!td) mlog << std::pair<logger::pri, std::string>{logger::pri::ERR, "Unable to load in texture"};
  GLuint image_format = GL_RGB; if(tn > 3) image_format = GL_RGBA;
  GLuint tex;
  glGenTextures(1, &tex);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, tw, th, 0, image_format, GL_UNSIGNED_BYTE, td);
  glGenerateMipmap(GL_TEXTURE_2D);
  stbi_image_free(td);

  Rend::Shader shader3dv("shaders/3d_basic_v.spv", GL_VERTEX_SHADER);
  Rend::Shader shader3df("shaders/3d_basic_f.spv", GL_FRAGMENT_SHADER);
  Rend::ShaderProgram program3d({shader3dv, shader3df});
  program3d.use_program();
  //glUniform1i(1, 0);
  Rend::Texture t("./assets/woodfloor.png");
  t.bind(3);
  program3d.use_program();

  Rend::UniformBuffer<engine_gl_ubo> engineGlUBO;
  engineGlUBO.buffer.time = 0;
  engineGlUBO.buffer.dt = 0;
  point_light sponza_light = {
			      glm::vec4{0.0f, 20.0f, 0.0f, 10000.0f},
			      glm::vec4{1.0f, 1.0f, 1.0f, 1.0f},
			      glm::vec4{0.0000001f, 0.00001f, 0.3f, 0.0f}
  };


  GLuint sponza_light_ubo;
  glGenBuffers(1, &sponza_light_ubo);
  glBindBuffer(GL_UNIFORM_BUFFER, sponza_light_ubo);
  glBufferData(GL_UNIFORM_BUFFER, sizeof(point_light), &sponza_light, GL_STREAM_DRAW);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);

  glBindBufferBase(GL_UNIFORM_BUFFER, 0, 0);
  glBindBufferBase(GL_UNIFORM_BUFFER, 5, sponza_light_ubo);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);
  Sponza sponza;
  PBRModelTextured pbr_model;
  sponza.sprog.use_program();
  glBindVertexArray(sponza.mesh.vao);
  glBindBuffer(GL_ARRAY_BUFFER, sponza.mesh.vbo);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(sizeof(float)*3));
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8*sizeof(float), (void*)(sizeof(float)*6));
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);
  glEnableVertexAttribArray(2);
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  
  Rend::FrameBuffer pre_fx{ // Frame buffer used before post fx
	  "PreFX FB",
	  {
		  Rend::FBTexture{Rend::Texture{}}, // Color
		  Rend::FBTexture{Rend::Texture{GL_DEPTH_COMPONENT}, Rend::FBTextureType::DEPTH_ATTACHMENT} // Depth
	  }
  };
  pre_fx.attach_attachments();

  if(!pre_fx.is_complete()) {
    err("Sponza Framebuffer not complete");
  }
  Rend::FrameBuffer quad_fb{
    "Postprocessing FB",
      {
	Rend::FBTexture{ Rend::Texture() } // Color
      }
  };
  Rend::Texture& quad_colorT = quad_fb.textures[0].tex;
  quad_fb.attach_attachments();
  if(!quad_fb.is_complete()) {
    err("PostFX FB not complete");
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  GLuint quad_vao;
  GLuint quad_vbo;
  glGenVertexArrays(1, &quad_vao);
  glGenBuffers(1, &quad_vbo);
  glBindVertexArray(quad_vao);
  glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
  glBufferData(GL_ARRAY_BUFFER, quad.size() * sizeof(float),
	       quad.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), 0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)( sizeof(float)*2 ));
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);
  glBindVertexArray(0);
  Rend::Shader quad_v("shaders/quad_sponza_buddha_v.spv", GL_VERTEX_SHADER);
  Rend::Shader quad_f("shaders/quad_sponza_buddha_f.spv", GL_FRAGMENT_SHADER);
  Rend::ShaderProgram quad_prog({quad_v, quad_f});

  GLuint skybox;
  glGenTextures(1, &skybox);
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_CUBE_MAP, skybox);
  std::string skybox_paths[6] = {
				 "assets/skybox/""right"".jpg",
				 "assets/skybox/""left"".jpg",
				 "assets/skybox/""top"".jpg",
				 "assets/skybox/""bottom"".jpg",
				 "assets/skybox/""front"".jpg",
				 "assets/skybox/""back"".jpg"
  };
  stbi_set_flip_vertically_on_load(false);
  for(std::size_t i = 0; i < 6; i++) {
    int tw = 0, th = 0, tn = 0;
    unsigned char* data = stbi_load(skybox_paths[i].c_str(), &tw, &th, &tn, 0);
    if(!data) {
      flog << "Unable to load in texture: " << skybox_paths[i] << std::endl;
    }
    GLenum imageformat = GL_RGB;
    if(tn > 3)
      imageformat = GL_RGBA;
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA, tw, th, 0, imageformat,
		 GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);
  }
  stbi_set_flip_vertically_on_load(true);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  GLuint skybox_vao;
  GLuint skybox_vbo;
  glGenVertexArrays(1, &skybox_vao);
  glGenBuffers(1, &skybox_vbo);
  glBindVertexArray(skybox_vao);
  glBindBuffer(GL_ARRAY_BUFFER, skybox_vbo);
  glBufferData(GL_ARRAY_BUFFER, (skyboxVertices.size() * sizeof(float)), skyboxVertices.data(),
	       GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float)*3, 0);
  glEnableVertexAttribArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  Rend::Shader skybox_vert("shaders/skybox_v.spv", GL_VERTEX_SHADER);
  Rend::Shader skybox_frag("shaders/skybox_f.spv", GL_FRAGMENT_SHADER);
  Rend::ShaderProgram skybox_prog({skybox_vert, skybox_frag});
  GLuint skybox_ubo;
  glGenBuffers(1, &skybox_ubo);
  uniform_buffer_3d skybox_ubo_data;
  skybox_ubo_data = {
		     glm::mat4(1.0f),
		     glm::mat4(1.0f),
		     glm::mat4(1.0f),
		     glm::vec4(0.0f)
  };

  Rend::ShaderProgram quad_prog2{ { Rend::Shader("shaders/quad_postfx_v.spv", GL_VERTEX_SHADER),
				 Rend::Shader("shaders/quad_postfx_f.spv", GL_FRAGMENT_SHADER) } };


  std::vector<glm::vec4> RTSpheres; // The first Vec4 is <Pos, radius>. The second is the color.
  const std::size_t RT_i_max = 3;
  const std::size_t RT_j_max = 3;
  for(std::size_t i = 0; i <= RT_i_max; i++) {
    for(std::size_t j = 0; j <= RT_j_max; j++) {
      RTSpheres.push_back(glm::vec4(i*400.0f - 600.f, j*400.0f - 600.f, 1000.f, 100.0f));
      glm::vec4 color{i/3.f + 0.2f, j/3.f + 0.2f, i*j/9.f + 0.2f, 1.0f};
      RTSpheres.push_back(color);
    }
  }
  GLuint sim_tex;
  glGenTextures(1, &sim_tex);
  glBindTexture(GL_TEXTURE_2D, sim_tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, eGlobals.width, eGlobals.height, 0, GL_RGBA, GL_FLOAT, nullptr);
  glBindTexture(GL_TEXTURE_2D, 0);
  GLuint sim_buf;
  glGenBuffers(1, &sim_buf);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, sim_buf);
  glBufferData(GL_SHADER_STORAGE_BUFFER, RTSpheres.size()*sizeof(glm::vec4), RTSpheres.data(), GL_DYNAMIC_DRAW);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
  Rend::Shader sim_shader{"shaders/test_sim_c.spv", GL_COMPUTE_SHADER};
  Rend::ShaderProgram sim_prog{{sim_shader}};
  Rend::Shader simr_shader_v{"shaders/test_sim_v.spv", GL_VERTEX_SHADER};
  Rend::Shader simr_shader_f{"shaders/test_sim_f.spv", GL_FRAGMENT_SHADER};
  Rend::ShaderProgram simr_prog{{simr_shader_f, simr_shader_v}};
  Rend::UniformBuffer<glm::mat4> sim_ubo;


  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  (void)io;
  ImGui::StyleColorsDark();
  ImGui_ImplGlfw_InitForOpenGL(win, true);
  ImGui_ImplOpenGL3_Init("#version 150");

  

  Rend::DebugCamera mainDCamera;

  float time = glfwGetTime();
  float dt = 0;
  glm::mat4 perspectiveM = glm::perspective(glm::radians(60.0f), 16.0f/9.0f, 0.1f,
					    10000.0f);
  glm::mat4 buddha_modelM = glm::mat4(1.0f);
  glm::vec3 buddha_pos = glm::vec3(0.0f, 100.0f, 0.0f);
  glm::vec3 buddha_scale = glm::vec3(100.0f);
  glm::vec4 buddha_outline_col = glm::vec4(1.0f);
  glm::vec3 camera_pos{136.f, 150.f, -8.f};
  glm::vec4 camera_ubo_data {camera_pos, 1.0f};
  GLuint camera_ubo;
  glGenBuffers(1, &camera_ubo);
  glBindBufferBase(GL_UNIFORM_BUFFER, 1, camera_ubo);
  GLuint debug_ubo_name;
  debug_ubo debug_ubo_1;
  glGenBuffers(1, &debug_ubo_name);
  glBindBufferBase(GL_UNIFORM_BUFFER, 2, debug_ubo_name);
  directional_light dlight;
  dlight.color = glm::vec4{0.0f};
  dlight.direction_intensity = glm::vec4{0.0f};
  GLuint dlight_ubo;
  glGenBuffers(1, &dlight_ubo);
  glBindBufferBase(GL_UNIFORM_BUFFER, 4, dlight_ubo);
  std::pair<double, double> mouse_posp;
  std::pair<double, double> mouse_posc;
  float mouse_speed = 0.5f;
  float horizontal_angle = 0.f;
  float vertical_angle = 0.f;
  bool init = true;
  bool raw_motion_disabled = false;
  float movement_speed = 200.0f;
  int E_KEY_pressed = GLFW_RELEASE;
  int Q_KEY_pressed = GLFW_RELEASE;
  int W_KEY_pressed = GLFW_RELEASE;
  int A_KEY_pressed = GLFW_RELEASE;
  int S_KEY_pressed = GLFW_RELEASE;
  int D_KEY_pressed = GLFW_RELEASE;
  int R_KEY_pressed = GLFW_RELEASE;
  float R_KEY_timer = 0.0f;
  bool switch_render = false;
  glBindVertexArray(sponza.mesh.vao);
  while (!glfwWindowShouldClose(win)) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::Begin("Debug");
    ImGui::InputFloat("Movement Speed", &movement_speed);
    ImGui::InputFloat("Camera FOV", &mainDCamera.fov);
    ImGui::InputFloat("Ambient Scaler", &debug_ubo_1.adsn[0]);
    ImGui::InputFloat("Diffuse Scaler", &debug_ubo_1.adsn[1]);
    ImGui::InputFloat("Specular Scaler", &debug_ubo_1.adsn[2]);
	sponza_light.position_intensity[0] = std::cos(time) * 5;
	sponza_light.position_intensity[1] = std::sin(time) * 5;
	ImGui::InputFloat("Point Light Pos Intensity", &sponza_light.position_intensity[3]);
    ImGui::InputFloat3("Point Light Falloff Constants[Q,L,C]", &sponza_light.falloff_constants[0]);
	ImGui::ColorEdit3("Point Light Color", &sponza_light.color[0]);
    ImGui::ColorEdit3("Directional Light color", &dlight.color.r);
    ImGui::InputFloat3("Directional Light direction", &dlight.direction_intensity.x);
    ImGui::InputFloat("Directional Light Intensity", &dlight.direction_intensity.w);
    ImGui::InputFloat3("Sponza Position", &sponza.mesh_inst.position[0]);
    ImGui::InputFloat3("Sponza Scale", &sponza.mesh_inst.scale[0]);
    ImGui::InputFloat4("Sponza Rotation [vhat, u]", &sponza.mesh_inst.rotation[0]);
	ImGui::InputFloat3("Cube Position", &pbr_model.position[0]);
	ImGui::InputFloat3("Cube Scale", &pbr_model.scale[0]);
	//ImGui::InputFloat4("Rough, F0, Metal", &pbr_model.properties[0][0]);
	//ImGui::InputFloat3("Cube Color", &pbr_model.properties[1][0]);
    if(ImGui::Button("Switch Render")) {
      switch_render = !switch_render;
    }
    if(ImGui::Button("Reload Sponza Shader")) {
      sponza.sprog.reload();
    }
	if(ImGui::Button("Reload PBR Shader"))
		pbr_model.sprog.reload();
    if(ImGui::Button("Reload POSTFX1 Shader")) {
      quad_prog.reload();
    }
    if(ImGui::Button("Reload POSTFX2 shader")) {
      quad_prog2.reload();
    }
    if(ImGui::Button("Reload Simulation Shaders")) {
      sim_prog.reload();
      simr_prog.reload();
    }

    perspectiveM = mainDCamera.getPerspectiveM();
    if (init) {
      glfwGetCursorPos(win, &mouse_posp.first, &mouse_posp.second);
      init = false;
    }
    glfwGetCursorPos(win, &mouse_posc.first, &mouse_posc.second);
    Q_KEY_pressed = glfwGetKey(win, GLFW_KEY_Q);
    E_KEY_pressed = glfwGetKey(win, GLFW_KEY_E);
    W_KEY_pressed = glfwGetKey(win, GLFW_KEY_W);
    A_KEY_pressed = glfwGetKey(win, GLFW_KEY_A);
    S_KEY_pressed = glfwGetKey(win, GLFW_KEY_S);
    D_KEY_pressed = glfwGetKey(win, GLFW_KEY_D);
    R_KEY_pressed = glfwGetKey(win, GLFW_KEY_R);
    if(!raw_motion_disabled) {
      horizontal_angle += mouse_speed * dt * (mouse_posc.first - mouse_posp.first);
      vertical_angle += mouse_speed * dt * (mouse_posp.second - mouse_posc.second);
      vertical_angle = std::clamp(vertical_angle, glm::radians(-70.0f), glm::radians(70.0f));
    }
    mainDCamera.ubo.buffer.dir = glm::vec4{std::cos(vertical_angle)*std::sin(horizontal_angle),
					   std::sin(vertical_angle),
					   -std::cos(vertical_angle)*std::cos(horizontal_angle), 0.0f};

    if(Q_KEY_pressed == GLFW_PRESS) {
      mainDCamera.ubo.buffer.position += movement_speed * dt * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    }
    if(E_KEY_pressed == GLFW_PRESS) {
      mainDCamera.ubo.buffer.position -= movement_speed * dt * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    }
    if(W_KEY_pressed == GLFW_PRESS) {
      mainDCamera.ubo.buffer.position += movement_speed * dt * mainDCamera.ubo.buffer.dir;
    }
    if(S_KEY_pressed == GLFW_PRESS) {
      mainDCamera.ubo.buffer.position -= movement_speed * dt * mainDCamera.ubo.buffer.dir;
    }
    if(A_KEY_pressed == GLFW_PRESS) {
      mainDCamera.ubo.buffer.position -= movement_speed * dt *
	glm::vec4( glm::cross(glm::vec3( mainDCamera.ubo.buffer.dir ),
			      glm::vec3{0.0f, 1.0f, 0.0f}), 1.0f );
      //stub
    }
    if(D_KEY_pressed == GLFW_PRESS) {
      //mainDCamera.ubo.buffer.position camera_pos += movement_speed * dt * glm::cross(camera_dir, glm::vec3{0.0f, 1.0f, 0.0f});
      mainDCamera.ubo.buffer.position += movement_speed * dt *
	glm::vec4( glm::cross(glm::vec3( mainDCamera.ubo.buffer.dir ),
			      glm::vec3{0.0f, 1.0f, 0.0f}), 1.0f );

      //stub

    }
    if(R_KEY_pressed == GLFW_PRESS) {
#define R_KEY_TIMER_THRESHOLD 0.5
      if(R_KEY_timer > R_KEY_TIMER_THRESHOLD)
      {
	R_KEY_timer = 0.0f;
	if (raw_motion_disabled) {
	  glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	  raw_motion_disabled = false;
	} else {
	  glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	  raw_motion_disabled = true;
        }
      }
    }

    ImGui::Text("Debug Output");
    ImGui::BeginChild("Scrolling");
    ImGui::Text("Horizontal Angle: %f", horizontal_angle);
    ImGui::Text("Vertical Angle: %f", vertical_angle);
    ImGui::Text("Camera Position: <%f,%f,%f>", mainDCamera.ubo.buffer.position.x,
		mainDCamera.ubo.buffer.position.y,
		mainDCamera.ubo.buffer.position.z);
    ImGui::Text("Frametime: %f ms", dt*1000);
    ImGui::Text("FPS: %f", 1/dt);
    ImGui::EndChild();
    ImGui::End();
    glm::mat4 viewM = mainDCamera.getViewM();
    glm::mat4 viewM_skybox = glm::mat4(glm::mat3(viewM));
    skybox_ubo_data.mvp = perspectiveM * viewM_skybox;
    skybox_ubo_data.normalM = viewM_skybox;
    glBindBuffer(GL_UNIFORM_BUFFER, debug_ubo_name);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(debug_ubo), &debug_ubo_1, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, dlight_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(dlight), &dlight, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, sponza_light_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(sponza_light), &sponza_light, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, skybox_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(uniform_buffer_3d), &skybox_ubo_data,
		 GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    engineGlUBO.upload();
    engineGlUBO.bind(0);
    mainDCamera.tick();
    mainDCamera.ubo.bind(1);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    pre_fx.bind();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if(!switch_render)
    {
      pre_fx.bind();
	  //sponza.mesh_inst.tick(perspectiveM, viewM);
	  //sponza.draw();
	  pbr_model.tick(perspectiveM, viewM);
	  pbr_model.draw();
	  glBindFramebuffer(GL_FRAMEBUFFER, 0);
      pre_fx.textures[0].tex.bind(0);
      pre_fx.textures[1].tex.bind(1);
      quad_prog.use_program();
      glBindVertexArray(quad_vao);
	  glDisable(GL_DEPTH_TEST);
      glDrawArrays(GL_TRIANGLES, 0, quad.size() / 4);
	  glEnable(GL_DEPTH_TEST);
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
    } else {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      sim_ubo.buffer = mainDCamera.getViewM();
      sim_ubo.upload();
      sim_ubo.bind(19);
      sim_prog.use_program();
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, sim_buf);
      glBindImageTexture(0, sim_tex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
      glDispatchCompute(eGlobals.width/10, eGlobals.height/10, 1);
      glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
      glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, sim_tex);
      simr_prog.use_program();
      glBindVertexArray(quad_vao);
      glDrawArrays(GL_TRIANGLES, 0, quad.size()/4);
      //for(std::size_t i = 0; i <= RT_i_max; i++) {
      //	for(std::size_t j = 0; j <= RT_j_max; j++) {
      //	  glm::vec4& pos = RTSpheres[2*( i*( RT_j_max + 1)  + j)];
      //	  pos.x += 10*sin(time*i*j);
      //	  pos.y += 10*cos(time*i*j);
      //	}
      //}
      glBindBuffer(GL_SHADER_STORAGE_BUFFER, sim_buf);
      glBufferData(GL_SHADER_STORAGE_BUFFER, RTSpheres.size() * sizeof(glm::vec4), RTSpheres.data(), GL_DYNAMIC_DRAW);
      glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }
    
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwPollEvents();
    glfwSwapBuffers(win);

    dt = glfwGetTime() - time;
    time += dt;
    engineGlUBO.buffer.dt = dt;
    engineGlUBO.buffer.time = time;
    
    //if(dt < 0.0166) {
    //  std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>( std::floor(16.6 - 1000*dt) )));
    //}
    R_KEY_timer += dt;
    mouse_posp = mouse_posc;

    E_KEY_pressed = GLFW_RELEASE;
    Q_KEY_pressed = GLFW_RELEASE;
    W_KEY_pressed = GLFW_RELEASE;
    A_KEY_pressed = GLFW_RELEASE;
    S_KEY_pressed = GLFW_RELEASE;
    D_KEY_pressed = GLFW_RELEASE;

  }
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  flog.close();
  glog.close();
  return 0;
}
