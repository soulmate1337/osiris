$input a_position, i_data0, i_data1, i_data2
$output v_texcoord0, v_color0, v_world, v_now, v_old

#include "post_common.sh"

// i_data0: anchor, radius. i_data1: HDR tint, intensity.
// i_data2: phase (charge/release/flight/impact/ground), progress, school, layer.
// Layer -6 projects the casting seal, -2 lights and ground marks, -1 air, >=0 a spark.
uniform vec4 u_spell[2]; // aim UV, time, refraction strength

// Curl of a sum of travelling sine potentials in the local horizontal plane.
vec2 curlNoise(vec2 p, float t)
{
	vec2 a = vec2(1.7, 2.3);
	vec2 b = vec2(-3.1, 1.6);
	vec2 c = vec2(4.5, -5.2);
	vec2 grad = a * cos(dot(p,a) - t) + .55*b * cos(dot(p,b) + 1.4*t)
		+ .24*c * cos(dot(p,c) - 1.8*t);
	return vec2(grad.y, -grad.x) * .18;
}

void main()
{
	float phase = i_data2.x;
	float t = i_data2.y;
	float school = i_data2.z;
	float layer = i_data2.w;
	float r = i_data0.w;
	float seed = fract(layer) * 6.283185;
	float time = u_spell[0].z;
	bool charging = phase == 0.0;
	bool flying = phase == 2.0;
	bool impact = phase >= 3.0;
	vec3 center = i_data0.xyz;
	vec3 right = worldDir(vec3(1.0,0.0,0.0));
	vec3 up = worldDir(vec3(0.0,1.0,0.0));
	vec3 look = worldDir(vec3(0.0,0.0,1.0));
	vec3 cam = worldPos(vec3(0.0,0.0,0.0));
	float power = i_data1.w;
	if (impact) center.y += phase == 3.0 ? .55*r : .16;
	if (charging) power *= .32 + .68*t;
	else if (phase == 6.0) power *= 1.0 - smoothstep(.72,1.0,t);
	else if (!flying) power *= 1.0 - smoothstep(.3,1.0,t);

	vec2 corner = a_position.xy;
	vec2 offset = corner * r;
	if (layer < -1.0)
	{
		offset *= 2.3;
	}
	else if (layer >= 0.0)
	{
		float index = floor(layer);
		float rand = fract(index*.618034 + seed);
		float life = flying ? fract(time*1.7 + rand) : t;
		float spread = charging ? (1.0-t)*(1.0-t) : 1.0-(1.0-life)*(1.0-life);
		float angle = seed + index*2.399963 + (charging ? 4.2*t : 1.2*life);
		if (school == 8.0) angle = floor(index*.5)*1.047198 + time*2.2;
		if (school == 10.0 || school == 5.0) angle += life*4.2;
		vec2 dir = vec2(cos(angle),sin(angle));
		vec2 p = dir * (.12 + spread*(.45+.7*rand));
		p += curlNoise(p + seed,time*3.0) * (.06+.22*spread);
		float height = (rand-.5)*spread;
		if (school == 10.0) height = life*.56 - .12;
		if (school == 6.0) height += life*(1.15-life*1.6);
		if (school == 1.0 || school == 4.0 || school == 9.0)
			height += life * (charging ? 1.0-life : .8);
		else if (school == 2.0) height += life*(.75-life);
		else if (school == 8.0) height = .28*sin(angle*2.0 + index) * spread;
		center += vec3(p.x,height,p.y) * min(r,2.4);
		float size = (.012+.02*rand)*min(r,1.6);
		float pixel = max(.0,dot(center-cam,look)) * u_pCam[4].w / u_pCam[0].y;
		offset = corner * max(size,pixel);
		offset.y *= school == 2.0 ? 3.6 : 1.9;
		offset = dir*offset.y + vec2(-dir.y,dir.x)*offset.x;
		power *= 1.65 * min(1.0,size/max(pixel,.0001));
		if (flying) power *= sin(life*3.141593);
	}
	float z = dot(center-cam,look);
	v_texcoord0 = corner;
	v_color0 = vec4(i_data1.xyz,power*smoothstep(.35,1.45,z));
	v_world = center;
	v_now = vec4(floor(layer),phase,t,school);
	v_old = vec4(r,seed,z,0.0);
	gl_Position = mul(u_viewProj,vec4(center + right*offset.x + up*offset.y,1.0));
}
