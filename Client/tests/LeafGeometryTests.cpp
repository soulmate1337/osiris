#define NOMINMAX
#define TCLIENT_NO_D3D9
#include <windows.h>
#include <array>
#include <cassert>
#include <cmath>
#include <functional>
#include <vector>
#include "../../Lib/Own/Engine Lib/Engine Lib/TD3D9.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/TRenderDevice.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/TGeoFX.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/TTreeModel.h"

int main()
{
	// Horizontal canopy, split along the diagonal as in an unindexed export.
	TREFINEJOB job;
	for( int i : { 0, 1, 2, 0, 2, 3 } )
	{
		float x = i == 1 || i == 2 ? 1.f : -1.f;
		float z = i < 2 ? -1.f : 1.f;
		job.m_vVERTEX.push_back({ { x, 0, z }, { 0, 1, 0 }, { x, z, 0, 0 } });
		job.m_vINDEX.push_back(unsigned(job.m_vINDEX.size()));
	}

	TGEOMESH mesh;
	CTLeaf::Run(job, 1.f, &mesh);
	assert(mesh.m_vINDEX.size() == 3 * 2 * 16 * 3);
	auto count = mesh.m_vVERTEX.size() / sizeof(TGEOVERTEX);
	for( auto i : mesh.m_vINDEX )
		assert(i < count);

	std::vector<TGEOVERTEX> vertices(count);
	memcpy(vertices.data(), mesh.m_vVERTEX.data(), mesh.m_vVERTEX.size());
	int centres = 0;
	float low = 0, high = 0;
	for( const auto& v : vertices )
	{
		assert(std::isfinite(v.m_vPOS.x) && std::isfinite(v.m_vPOS.y) && std::isfinite(v.m_vPOS.z));
		low = TMin(low, v.m_vPOS.y);
		high = TMax(high, v.m_vPOS.y);
		if( v.m_vUV[0] == 0 && v.m_vUV[1] == 0 )
		{
			assert(D3DXVec3LengthSq(&v.m_vPOS) < 1e-10f);
			centres++;
		}
	}
	assert(centres == 6 && high - low > 0.8f);

	// A vertical spray must gain depth too, with no displacement at the branch.
	for( auto& v : job.m_vVERTEX )
	{
		std::swap(v.m_vPOS.y, v.m_vPOS.z);
		v.m_vPOS.y += 5.f;
		v.m_vNORMAL = D3DXVECTOR3(0, 0, 1);
	}
	TGEOMESH vertical;
	CTLeaf::Run(job, 1.f, &vertical);
	assert(vertical.m_vVERTEX.size() == mesh.m_vVERTEX.size());
	memcpy(vertices.data(), vertical.m_vVERTEX.data(), vertical.m_vVERTEX.size());
	low = high = 0;
	for( const auto& v : vertices )
	{
		low = TMin(low, v.m_vPOS.z);
		high = TMax(high, v.m_vPOS.z);
		if( v.m_vUV[0] == 0 && v.m_vUV[1] == 0 )
			assert(v.m_vPOS.x == 0 && v.m_vPOS.y == 5 && v.m_vPOS.z == 0);
	}
	assert(high - low > 0.8f);

	TGEOMESH single;
	CTLeaf::Run(job, 0.f, &single);
	assert(single.m_vINDEX.size() == 2 * 16 * 3);
	job.m_nMaxTriangles = 4;
	TGEOMESH limited;
	CTLeaf::Run(job, 1.f, &limited);
	assert(limited.m_vINDEX.size() == 4 * 3);

	// Both detail levels use the same branch layout and finite unit normals.
	for( float scale : { 0.f, 1.f } )
	{
		size_t budget = 60000;
		for( bool close : { true, false } )
		{
			TGEOMESH trunk, crown;
			CTTreeModel::Build({0,0,0}, {0,8,0}, {5,3,5}, 42, 1, close, trunk, crown, scale);
			size_t indices = trunk.m_vINDEX.size() + crown.m_vINDEX.size();
			assert(indices < budget);
			budget = indices;
			for( auto part : { &trunk, &crown } )
			{
				assert(part->m_bReady && !part->m_vINDEX.empty());
				vertices.resize(part->m_vVERTEX.size()/sizeof(TGEOVERTEX));
				memcpy(vertices.data(), part->m_vVERTEX.data(), part->m_vVERTEX.size());
				for( auto index : part->m_vINDEX )
					assert(index < vertices.size());
				for( auto& v : vertices )
				{
					assert(std::isfinite(D3DXVec3LengthSq(&v.m_vPOS)));
					assert(fabsf(D3DXVec3LengthSq(&v.m_vNORMAL)-1) < 0.001f);
				}
			}
		}
	}
}
