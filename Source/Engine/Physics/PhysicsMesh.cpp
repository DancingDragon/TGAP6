#include "Engine.pch.h"
#include "PhysicsMesh.h"
#include <ThirdParty/Box3D/types.h>
#include <ThirdParty/Box3D/collision.h>
#include <ThirdParty/Box3D/box3d.h>
#include <Engine.h>
#include <Physics/PhysicsWorld.h>
#include "Box3DTranslations.h"

PhysicsMesh::~PhysicsMesh()
{
    b3DestroyMesh((b3MeshData*)meshData);
}

bool PhysicsMesh::Load(const nlohmann::json& someData)
{
    return true;
}

bool PhysicsMesh::Create(BodyHandle aBodyHandle, const PhysicsMeshDescription& aDesc)
{

   
    b3MeshDef def = { 0 };
    def.vertices = reinterpret_cast<b3Vec3*>(aDesc.vertices);
    def.vertexCount = aDesc.vertexCount;
    def.indices = aDesc.indices;       // 3 per triangle
    def.triangleCount = aDesc.triangleCount;
    def.weldVertices = aDesc.weldVertices;
    def.identifyEdges = aDesc.identifyEdges;
    b3MeshData* mesh = b3CreateMesh(&def, NULL, 0);
    meshData = mesh;
    b3Mesh b3meshShape;
    b3meshShape.data = mesh;
    b3meshShape.scale = b3Vec3{ 1.0f, 1.0f, 1.0f };

    b3ShapeDef shapeDef = b3DefaultShapeDef();
    shapeDef.userData = aBodyHandle.GetUserData();
    shapeDef.filter.categoryBits = 1;
    bodyHandle = aBodyHandle;
    b3ShapeId id = b3CreateMeshShape(HandleToId(aBodyHandle), &shapeDef, mesh, b3meshShape.scale);

    return true;
}

void PhysicsMesh::DrawGizmos()
{
}
