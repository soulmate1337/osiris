// Leaves in the wind, in world coordinates. p: seconds, how far in world units, the height
// where it starts, 1 / the height over which it grows. The same in the picture (ffp_vs.sc) and
// in the shadow map (post_shadow_vs.sc), so a leaf stays under its own shadow.
vec3 leafWind( vec3 w, vec4 p)
{
	float a = p.y * clamp( (w.y - p.z) * p.w, 0.0, 1.0);
	float fSway = sin( p.x * 1.1 + w.x * 0.25 + w.z * 0.2) * 0.6 + sin( p.x * 1.9 + w.x * 0.5 - w.z * 0.4) * 0.4;
	float fLeaf = sin( p.x * 5.3 + w.x * 3.1 + w.y * 2.3 + w.z * 2.7) * 0.3 + sin( p.x * 3.7 - w.x * 1.9 + w.z * 3.3) * 0.25;

	w.xz += (vec2( 0.8, 0.6) * (0.3 + fSway) + vec2( -0.6, 0.8) * fLeaf) * a;
	w.y += fLeaf * 0.5 * a;
	return w;
}
