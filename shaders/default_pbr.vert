#version 460 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;

layout(location = 0) out vec3 opos;
layout(location = 1) out vec3 onormal;
layout(location = 2) out vec2 ouv;


layout(std140, binding = 6) uniform mvp_buffer{
  mat4 mvp;
  mat4 model;
  mat4 normalM;
  vec4 texcoord_offset;
};

void main() {
	gl_Position = mvp * vec4(pos, 1.0f);
	opos = ( model * vec4(pos, 1.0f) ).xyz;
	ouv = uv;
	onormal = mat3(transpose(inverse(model))) * normal;
}
