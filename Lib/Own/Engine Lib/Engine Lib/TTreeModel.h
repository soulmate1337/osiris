#pragma once

// A matched pair of local-space meshes. Only the original dimensions and materials
// are retained. The axis of each fork ends inside its own cluster of leaves.
class CTTreeModel
{
	using V = D3DXVECTOR3;
	struct Surface
	{
		std::vector<TGEOVERTEX> vertices;
		std::vector<uint32_t> indices;

		void Point(V p, V n, float u, float v)
		{
			D3DXVec3Normalize(&n, &n);
			vertices.push_back({p, n, {u,v,u,v}});
		}

		void Join(int sides)
		{
			uint32_t a = uint32_t(vertices.size()) - 2 * (sides + 1);
			for( int i=0; i<sides; ++i, ++a )
			{
				uint32_t b = a + sides + 1;
				indices.insert(indices.end(), {a,a+1,b,b,a+1,b+1});
			}
		}

		void Store(TGEOMESH& out)
		{
			out.m_vVERTEX.resize(vertices.size() * sizeof(TGEOVERTEX));
			memcpy(out.m_vVERTEX.data(), vertices.data(), out.m_vVERTEX.size());
			out.m_vINDEX.swap(indices);
		}
	};

	static V Radial(float a) { return V(cosf(a), 0, sinf(a)); }

	// Parallel transport the section along a quadratic centreline to avoid twisted bark.
	static void Limb(Surface& wood, V start, V bend, V end, float base, float tip, int sides, int steps)
	{
		V u(1,0,0);
		V tangent = bend - start;
		D3DXVec3Normalize(&tangent, &tangent);
		if( fabsf(tangent.x) > 0.85f )
			u = V(0,0,1);
		V chord = end - start;
		float length = TMax(0.0001f, D3DXVec3Length(&chord));
		for( int j=0; j<=steps; ++j )
		{
			float t = float(j) / steps, s = 1-t;
			V centre = start*(s*s) + bend*(2*s*t) + end*(t*t);
			tangent = (bend-start)*s + (end-bend)*t;
			D3DXVec3Normalize(&tangent, &tangent);
			V v;
			D3DXVec3Cross(&v, &tangent, &u);
			D3DXVec3Normalize(&v, &v);
			D3DXVec3Cross(&u, &v, &tangent);
			for( int i=0; i<=sides; ++i )
			{
				float a = 6.2831853f * (i % sides) / sides;
				V n = u*cosf(a) + v*sinf(a);
				float flute = 1 + (0.06f + 0.13f*s*s)*cosf(5*a + t*1.7f);
				float radius = tip + (base-tip)*s*(0.6f+0.4f*s);
				wood.Point(centre + n*(radius*flute), n + tangent*((base-tip)/length),
					float(i)/sides, 1-t*length/(base*5));
			}
			if(j) wood.Join(sides);
		}
	}

	static void Cluster(Surface& leaves, V centre, V size, float phase, int sides, int rings)
	{
		for( int j=0; j<=rings; ++j )
		{
			float t = float(j)/rings;
			float lat = (t-0.5f)*3.14159265f;
			for( int i=0; i<=sides; ++i )
			{
				float a = 6.2831853f * (i % sides) / sides;
				V n = Radial(a)*cosf(lat);
				n.y = sinf(lat);
				float r = 1 + 0.14f*sinf(n.x*5 + n.y*3 + phase)*cosf(n.z*6 - phase);
				V p(n.x*size.x, n.y*size.y, n.z*size.z);
				leaves.Point(centre+p*r, n, 2.0f*i/sides, 1-t);
			}
			if(j) leaves.Join(sides);
		}
	}

	// Layer tapered sprays around a twig. Each follows an arch from its
	// attachment to a hanging tip and folds down on both sides of the midrib.
	static void Spray(Surface& leaves, V centre, V size, float phase, bool close)
	{
		int rows = close ? 4 : 2;
		for( int k=0; k<(close ? 13 : 8); ++k )
		{
			float a = phase + 2.39996f*k;
			V dir = Radial(a), side = Radial(a+1.5708f);
			float lift = 0.83f*cosf(k*1.93f+phase);
			for( int j=0; j<=rows; ++j )
			{
				float t = float(j)/rows;
				for( int i=-1; i<=1; ++i )
				{
					float width = 0.22f+0.38f*sinf(t*2.8f);
					V offset = dir*(t*1.12f-0.09f) + side*(i*width);
					offset.y = t*(lift+0.86f-0.98f*t)-i*i*width*0.39f;
					V n = dir*(t*0.8f) + side*(i*0.42f);
					n.y = 0.65f+lift*0.34f;
					leaves.Point(centre + V(offset.x*size.x,offset.y*size.y,offset.z*size.z),
						n, 0.5f+i*0.5f, t);
				}
				if(j) leaves.Join(2);
			}
		}
	}

public:
	static void Build(V foot, V crown, V extent, unsigned seed, float fullness, bool nearTree,
		TGEOMESH& bark, TGEOMESH& foliage, float opaqueScale = 0)
	{
		Surface wood, leaves;
		auto random = [&]() { seed = seed*1664525u+1013904223u; return float(seed>>8)/16777216.f; };
		const V up(0,1,0);
		float height = crown.y + extent.y - foot.y;
		float width = TMin(extent.x, extent.z);
		float radius = TMin(height*0.063f, width*0.24f);
		float phase = random()*6.2831853f;
		V waist = foot + up*(height*0.29f) + Radial(phase)*radius*0.48f;
		V fork = crown - up*(extent.y*0.12f);
		V base = foot-up*radius*1.65f;
		Limb(wood, base, waist, fork, radius*1.68f, radius*0.61f, nearTree?20:10, nearTree?10:5);

		for( int i=0; i<8; ++i )
		{
			V dir = Radial(phase+i*0.7854f+random()*0.32f);
			V root = foot + dir*(radius*(2.5f+random()*1.7f));
			Limb(wood, foot+up*radius*2.65f, foot+dir*radius*1.55f+up*radius*0.23f,
				root-up*radius*0.73f, radius*0.96f, radius*0.09f, nearTree?9:5, nearTree?6:3);
		}

		for( int i=0; i<11; ++i )
		{
			float angle = phase + 2.39996f*i;
			float level = i/10.0f;
			float reach = (0.57f+0.12f*random())*sqrtf(1-level*level);
			V dir = Radial(angle);
			V target = crown + V(dir.x*extent.x*reach, extent.y*(level-0.39f), dir.z*extent.z*reach);
			float t = 0.66f + level*0.34f, s = 1-t;
			V start = base*(s*s) + waist*(2*s*t) + fork*(t*t);
			V elbow = start + (target-start)*0.42f + Radial(angle+1.57f)*(radius*sinf(angle)) - up*(extent.y*0.06f);
			V joint = (start+elbow*2+target)*0.25f;
			Limb(wood, start, elbow, target, radius*0.43f, radius*0.075f, nearTree?9:5, nearTree?6:3);
			V size = extent*(0.32f+0.065f*fullness);
			size.y *= 1.14f;
			if( opaqueScale > 0 )
				Cluster(leaves, target, size, angle, nearTree?14:8, nearTree?9:5);
			else
				Spray(leaves, target, size, angle, nearTree);
			for( int k : {-1,1} )
			{
				V side = Radial(angle+k*1.35f);
				V bud = target + V(side.x*size.x, -size.y*0.42f, side.z*size.z)*0.81f;
				Limb(wood, joint, (joint+bud)*0.5f+dir*radius, bud,
					radius*0.20f, radius*0.032f, nearTree?6:4, nearTree?4:2);
				if( opaqueScale > 0 )
					Cluster(leaves, bud, size*0.61f, angle+k, nearTree?10:6, nearTree?6:4);
				else
					Spray(leaves, bud, size*0.72f, angle+k, nearTree);
			}
		}
		wood.Store(bark);
		leaves.Store(foliage);
		if( nearTree && opaqueScale > 0 )
		{
			TREFINEJOB job;
			job.m_fScale = opaqueScale;
			CTCrown::Run(job, fullness, &foliage, 3200);
		}
		bark.m_bReady = foliage.m_bReady = true;
	}
};
