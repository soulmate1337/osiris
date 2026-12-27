$input a_position, i_data0, i_data1, i_data2
$output v_texcoord0, v_color0, v_now, v_old

#include "post_common.sh"

// Cards of SpellDraw.h that face the camera. i_data0: middle, half its size. i_data2.w says which:
// -3 a flipbook: i_data1 is the way up on the screen, soot, strength; i_data2 picture, page, mirrored.
// -4 a glowing streak: i_data1 is color, strength; i_data2 half its way in the world.
// -5 the lava column: i_data0 foot, half width; i_data2 height, gone, seed.

void main()
{
	float layer = i_data2.w;
	float r = i_data0.w;
	vec3 right = worldDir(vec3(1.0,0.0,0.0));
	vec3 up = worldDir(vec3(0.0,1.0,0.0));
	vec3 look = worldDir(vec3(0.0,0.0,1.0));
	vec3 cam = worldPos(vec3(0.0,0.0,0.0));
	vec2 c = a_position.xy;
	vec3 p = i_data0.xyz;
	float fade = 1.0;
	if (layer < -4.5)
	{
		vec3 side = normalize(vec3(p.z-cam.z,0.0,cam.x-p.x) + vec3(.00001,0.0,0.0));
		p += side*(c.x*r) + vec3(0.0,(c.y*.5+.5)*i_data2.x,0.0);
	}
	else if (layer < -3.5)
	{
		vec3 side = normalize(cross(i_data2.xyz,p-cam) + vec3(0.0,.00001,0.0));
		float pixel = max(.0,dot(p-cam,look)) * u_pCam[4].w / u_pCam[0].y;
		float wide = max(r,pixel*1.1);
		fade = min(1.0,1.5*r/wide);
		p += i_data2.xyz*(c.y*(1.0+wide/max(length(i_data2.xyz),.001))) + side*(c.x*wide);
	}
	else
	{
		// Seen from behind, a tail is shorter.
		float along = length(i_data1.xy);
		vec2 d = i_data1.xy/max(along,.001);
		vec2 o = d*(c.y*r*mix(.55,1.0,min(1.0,along))) + vec2(d.y,-d.x)*(c.x*r);
		p += right*o.x + up*o.y;
	}
	float z = dot(p-cam,look);
	v_texcoord0 = c;
	v_color0 = vec4(i_data1.xyz,i_data1.w*fade*smoothstep(.35,1.45,z));
	v_now = vec4(layer,i_data2.xyz);
	v_old = vec4(r,0.0,z,0.0);
	gl_Position = mul(u_viewProj,vec4(p,1.0));
}
