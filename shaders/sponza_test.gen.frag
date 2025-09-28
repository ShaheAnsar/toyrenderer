#version 460 core
/* Input Variables */
layout(location=3) in vec3 pos;
layout(location=4) in vec3 normal;
layout(location=5) in vec2 uv;


/*Output Variables*/
layout(location=0) out vec4 color;


/* Textures */

layout(binding=0) uniform sampler2D ambient_t;// Ambient color texture
layout(binding=1) uniform sampler2D diffuse_t;// Diffuse color texture
layout(binding=2) uniform sampler2D specular_t;// Specular color texture
layout(binding=3) uniform sampler2D normal_t;// Normal texture


/* Uniform Buffers */

/* Point Light UBO */
struct PointLight{
   vec4 pos_int; // Position(x,y,z) + Intensity(w)
   vec4 pcolor; // Color
   vec4 fallof_c; // Falloff coefficients
};
layout(std140, binding = 0) uniform plight_block {PointLight plight;};
/* DirectionalLight UBO */
struct DirectionalLight{
   vec4 dlight_direction; // Direction of dir light
   vec4 dlight_color; // Color of dir light
};
layout(std140, binding = 4) uniform dlight_block {DirectionalLight dlight;};
/*  */
struct Camera{
   vec4 position; // Position of camera
   vec4 up; // Vector indication up of camera
   vec4 dir; // Direction in which camera is pointing
};
layout(std140, binding = 2) uniform camera_block {Camera camera;};
/*  */
struct Debug{
   vec4 adsn; // Ambient, Diffuse, Specular, Normal mods
};
layout(std140, binding = 3) uniform debug_block {Debug debug;};
/*  */
struct SimpleMaterial{
   vec4 ambient_c; // Ambient color
   vec4 diffuse_c; // Diffuse color
   vec4 specular_c; // Specular color
};
layout(std140, binding = 1) uniform mat_block {SimpleMaterial mat;};


vec4 calc_diffuse() {
  //return vec4(0.0f);
  vec4 diffuse_tex;
  vec4 diffuse_c = mat.diffuse_c;
  vec4 adsn = debug.adsn;
  vec4 pos_int = plight.pos_int;
  vec4 dlight_direction = dlight.dlight_direction;
  vec4 dlight_color = dlight.dlight_color;
  vec4 fallof_c = plight.fallof_c;
  if(diffuse_c.a > 0.1f)
    diffuse_tex = texture(diffuse_t, uv);
  else
    diffuse_tex = vec4( 1.0f );
  if(diffuse_tex.a < 0.5f)
    discard;

  float pfalloff = dot(pos_int.xyz - pos, pos_int.xyz - pos) * fallof_c.x
    + distance(pos_int.xyz, pos) * fallof_c.y + fallof_c.z;
  float plight_d = clamp(dot(normal, normalize(pos_int.xyz - pos))
			 , 0.0f, 1.0f)/pfalloff;
  float dlight_d = clamp(dlight_direction.w *
			 dot(normal, normalize(-dlight_direction.xyz)),
			 0.0f, 1.0f);
  //vec3 dlight_cel = (texture(cel_shade_t, vec2( 0, dlight_d ) ).xyz);
  //vec3 plight_cel = (texture(cel_shade_t, vec2( 0, plight_d ) ).xyz);
  //vec4 tlight = vec4( diffuse_c.xyz, 1.0f ) * vec4( plight_cel * pcolor.xyz +
						//dlight_cel * dlight_color.xyz, 1.0f);
  //return tlight * adsn.y * diffuse_tex;
  return vec4(vec3( plight_d + dlight_d ), 1.0f) * vec4(adsn.yyy, 1.0f) * diffuse_tex * vec4(diffuse_c.rgb, 1.0f); /* texture(diffuse_t, uv)*/;
}

vec4 calc_specular() {
  vec4 specular_tex;
  vec4 specular_c = mat.specular_c;
  vec4 adsn = debug.adsn;
  vec4 pos_int = plight.pos_int;
  vec4 dlight_direction = dlight.dlight_direction;
  vec4 dlight_color = dlight.dlight_color;
  vec4 fallof_c = plight.fallof_c;
  if(specular_c.a > 0.1f)
    specular_tex = vec4( texture(specular_t, uv).rgba );
  else
    specular_tex = vec4( 1.0f );

  float pfalloff = dot(pos_int.xyz - pos, pos_int.xyz - pos) * fallof_c.x
    + distance(pos_int.xyz, pos) * fallof_c.y + fallof_c.z;
  vec3 half_vec_p = normalize(normalize( pos_int.xyz - pos  ) + normalize( camera.position.xyz - pos ));
  vec3 half_vec_d = normalize(normalize( -dlight_direction.xyz  ) + normalize( camera.position.xyz - pos ));

  //float plight_c = min(1.0/pfalloff, 1.0f) * clamp( dot(normalize(reflect(pos - pos_int.xyz, normal)),
  //							normalize(camera.position.xyz - pos)) , 0.0f, 1.0f);
  float plight_c = min(1.0f/pfalloff, 1.0f) * clamp(dot(half_vec_p,
							normal), 0.0f, 1.0f);
  plight_c = pow(plight_c, 8);
  //float dlight_c = dlight_direction.w * clamp(dot(normalize(reflect(dlight_direction.xyz, normal)),
  //						  normalize(camera.position.xyz - pos)) , 0.0f, 1.0f);
  float dlight_c = dlight_direction.w * clamp(dot(half_vec_d, normal), 0.0f, 1.0f);
  dlight_c = pow(dlight_c, 8);
  //vec4 plight_cel = vec4(texture(cel_shade_t, vec2(0, plight_c)).rgb, 1.0f);
  //vec4 dlight_cel = vec4(texture(cel_shade_t, vec2(0, dlight_c)).rgb, 1.0f);
  return adsn.z * vec4(vec3( plight_c + dlight_c ), 1.0f ) * specular_tex * vec4(specular_c.rgb, 1.0f); /* /*(specular_c.w * texture(specular_t, uv) )*/
}

vec4 calc_ambient() {
  vec4 ambient_tex;
  vec4 ambient_c = mat.ambient_c;
  vec4 adsn = debug.adsn;
  if(ambient_c.a > 0.1f)
    ambient_tex = texture(ambient_t, uv);
  else
    ambient_tex = vec4(1.0f);
  //return adsn.x * vec4(0.1f);
  return vec4(vec3(0.2f), 1.0f) * ambient_tex;
  //return adsn.x * vec4(ambient_c.rgb, 1.0f)* texture(ambient_t, uv) * pcolor;
}



void main() {
  vec4 diff = calc_diffuse();
  vec4 spec = calc_specular();
  vec4 ambi = calc_ambient();
  color = vec4(diff.rgb + spec.rgb + ambi.rgb, diff.a * ambi.a);
  //if(( bitmap.w & 1 ) == 1) {
  //  //color = texture(normal_t, uv);
  //  color.a = 1.0f;
  //}
}
