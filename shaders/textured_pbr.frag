#version 460 core

const float PI = 3.141592653589793;
const int ROUGHNESS = 0;
const int FRESNEL = 1;
const int METALLIC = 2;

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;

layout(location = 0) out vec4 col;

layout(std140, binding = 4) uniform dlight_ubo {
	vec4 direction_intensity;
	vec4 dcolor;
};

layout(std140, binding = 5) uniform plight_ubo {
	vec4 pos_int;
	vec4 plight_color;
	vec4 falloff_constants;
};

layout(std140, binding = 1) uniform camera_ubo {
	vec4 cam_pos;
};

layout(std140, binding = 0) uniform time_ubo {
	float time;
	float dt;
};

layout(binding = 0) uniform sampler2D albedo;
layout(binding = 1) uniform sampler2D metal;
layout(binding = 2) uniform sampler2D rough;



float rand(vec2 c){
	return fract(sin(dot(c.xy ,vec2(12.9898,78.233))) * 43758.5453);
}

float noise(vec2 p, float freq ){
	float unit = 1920/freq;
	vec2 ij = floor(p/unit);
	vec2 xy = mod(p,unit)/unit;
	//xy = 3.*xy*xy-2.*xy*xy*xy;
	xy = .5*(1.-cos(PI*xy));
	float a = rand((ij+vec2(0.,0.)));
	float b = rand((ij+vec2(1.,0.)));
	float c = rand((ij+vec2(0.,1.)));
	float d = rand((ij+vec2(1.,1.)));
	float x1 = mix(a, b, xy.x);
	float x2 = mix(c, d, xy.x);
	return mix(x1, x2, xy.y);
}

float pNoise(vec2 p, int res){
	float persistance = .5;
	float n = 0.;
	float normK = 0.;
	float f = 4.;
	float amp = 1.;
	int iCount = 0;
	for (int i = 0; i<50; i++){
		n+=amp*noise(p, f);
		f*=2.;
		normK+=amp;
		amp*=persistance;
		if (iCount == res) break;
		iCount++;
	}
	float nf = n/normK;
	return nf*nf*nf*nf;
}

float D_GGX(vec3 N, vec3 h, float r) {
	float dNh = clamp(dot(N, h), 0.0, 1.0);
	float a = dNh * r; 
	float k = r/ (1.0 - dNh*dNh + a*a);
	return k * 	k * (1/PI);
}

float G_SmithGGXCorr(vec3 N, vec3 v, vec3 l, float r) {
	r *= r;
	float dNv = abs(dot(N, v)) + 1e-5;
	float dNl = clamp(dot(N, l), 0.0, 1.0) + 1e-5;
	float GGXV = dNl * sqrt(dNv*dNv * (1.0 - r) 
			+ r);
	float GGXL = dNv * (dNl * dNl * (1.0 - r) 
			+ r);
	return 0.5/(GGXV + GGXL);
}

float G_SchlickGGX(vec3 n, vec3 v, float r) {
	float k = r/8.0;
	float num = max(dot(n, v), 0.0);
	float denom = num * (1.0 - k) + k;
	return num/denom;
}

float G_Smith(vec3 n, vec3 v, vec3 l, float r) {
	float ggx1 = G_SchlickGGX(n, l, r);
	float ggx2 = G_SchlickGGX(n, v, r);
	return ggx1 * ggx2;
}


vec3 F_Schlick(float u, vec3 f0) {
	float f = pow(1.0 - u, 5.0);
	return vec3(f) + f0 * (1.0 - f);
}


float Fd_Lambert() {
	return 1.0/PI;
}

vec3 plight_radiance() {
	float r = distance(pos_int.xyz, pos);
	return plight_color.rgb * pos_int.w/(falloff_constants.x*r*r + falloff_constants.y*r + falloff_constants.z);
}

vec3 calc_point(vec3 norm, vec3 view, vec3 f0, vec3 base_color, float r, float m) {
	//vec3 diffcolor = (1.0 - m) * base_color.rgb;
	vec3 radiance = plight_radiance();
	vec3 light = normalize(pos_int.xyz - pos);
	vec3 h = view + light;
	h = normalize(h);
	vec3 F = F_Schlick(clamp(dot(h, light), 0.0, 1.0), f0);
	vec3 kD = vec3(1.0) - F;
	vec3 kS = F;
	kD *= 1.0 - m;
	vec3 spec = vec3(D_GGX(norm, h, r)*G_SmithGGXCorr(norm, view, light, r)
		* F);
	spec /= 4.0*max(dot(norm, view), 0.0)*max(dot(norm, light), 0.0) + 1e-5;
	vec3 diff = Fd_Lambert()*kD*base_color.rgb;
	return (spec + diff) * max(dot(norm, light), 0.0)*radiance;
}

vec3 calc_directional(vec3 norm, vec3 view, vec3 f0, vec3 base_color, float r, float m) {
	//vec3 diffcolor = (1.0 - m) * base_color.rgb;
	vec3 radiance = direction_intensity.w * dcolor.rgb;
	vec3 light = normalize(-direction_intensity.xyz);
	vec3 h = view + light;
	h = normalize(h);
	vec3 F = F_Schlick(clamp(dot(h, light), 0.0, 1.0), f0);
	vec3 kD = vec3(1.0) - F;
	vec3 kS = F;
	kD *= 1.0 - m;
	vec3 spec = vec3(D_GGX(norm, h, r)*G_SmithGGXCorr(norm, view, light, r)
		* F);
	spec /= 4.0*max(dot(norm, view), 0.0)*max(dot(norm, light), 0.0) + 1e-3;
	vec3 diff = Fd_Lambert()*kD*base_color.rgb;
	return (spec + diff) * max(dot(norm, light), 0.0)*radiance;
}

void main() {
	vec3 norm = normalize(normal);
	vec3 view = normalize(cam_pos.xyz - pos);
	//float r = constants[ROUGHNESS]; //* pNoise(uv, 4);
	float r = texture(rough, uv).r;
	float m = texture(metal, uv).r;
	vec3 base_color = texture(albedo, uv).rgb;
	r *= r;
	float refl = 0.04f;
	//vec3 f0 = 0.16 * refl * refl * (1.0 - m) + base_color.rgb * m;
	vec3 f0 = mix(refl*vec3(1.0), base_color.rgb, m);
	col.a = 1.0f;
	col.rgb = calc_directional(norm, view, f0, base_color, r, m) + calc_point(norm, view, f0, base_color, r, m) + 0.2 * base_color.rgb;
	col.rgb = col.rgb/(col.rgb + vec3(1.0));
	//col = texture(rough, uv);
	//col.rgb = pow(col.rgb, vec3(1.0/2.2));
	//col.rgb =  vec3(r);
}
