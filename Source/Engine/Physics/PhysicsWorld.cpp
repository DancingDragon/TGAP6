#include <Engine.pch.h>

#include "PhysicsWorld.h"
#include <Scene/EngineComponents/Geometry.h>
#include "Transform.h"
#include "Vector3.hpp"
#include "Quaternion.h"
#include <cassert>
#include "Box3DTranslations.h"
#include <Logger.h>
#include <Renderer/Renderer.h>
#include <Vector4.hpp>
#include <Renderer/RHI/Objects/Mesh.h>
#include <Scene/Entity.h>

PhysicsWorld::PhysicsWorld()	
{
	//int a = max(5, 4);
}

PhysicsWorld::~PhysicsWorld()
{
}


Mesh* CreateHull(const b3HullData* hull)
{
	const b3Vec3* points = b3GetHullPoints(hull);
	const b3HullHalfEdge* edges = b3GetHullEdges(hull);
	const b3HullFace* faces = b3GetHullFaces(hull);
	const b3Plane* planes = b3GetHullPlanes(hull);
	if (!points || !edges || !faces || !planes)
	{
		//error
		return nullptr;
	}

	std::vector<Mesh::Element> elements;
	Mesh::Element element;
	element.indexOffset = 0;
	element.vertexOffset = 0;


	std::vector<Vertex> verticies;
	std::vector<unsigned> indicies;

	for (int faceIdx = 0; faceIdx < hull->faceCount; ++faceIdx)
	{
		const b3HullFace face = faces[faceIdx];
		const b3Vec3 normal = planes[faceIdx].normal;
		const uint8_t startEdge = face.edge;

		// First pass: count loop length so we know how to fan it. b3 hull
		// faces are bounded (max half-edge count fits a uint8_t) so this
		// terminates cleanly.
		uint8_t e = startEdge;
		int loopLen = 0;
		do
		{
			loopLen += 1;
			e = edges[e].next;
			if (loopLen > 256)
			{
				//serious error
				return nullptr;
			}
		} while (e != startEdge);

		if (loopLen < 3)
		{
			continue;
		}

		// Second pass: emit fan. Collect the loop's vertex indices on the stack.
		// loopLen <= 256.
		uint8_t loop[256];
		e = startEdge;
		for (int i = 0; i < loopLen; ++i)
		{
			loop[i] = edges[e].origin;
			e = edges[e].next;
		}

		b3Vec3 p0 = points[loop[0]];
		Vertex v0;
		v0.position = FromVec3(p0).ToXYZ1();
		v0.normal = FromVec3(normal);
		//v0.color = 
		for (int i = 1; i < loopLen - 1; ++i)
		{
			b3Vec3 p1 = points[loop[i]];
			b3Vec3 p2 = points[loop[i + 1]];

			Vertex v1;
			v1.position = FromVec3(p1).ToXYZ1();
			v1.normal = FromVec3(normal);
			Vertex v2;
			v2.position = FromVec3(p2).ToXYZ1();
			v2.normal = FromVec3(normal);

			indicies.push_back(static_cast<unsigned>(loop[0]));
			indicies.push_back(static_cast<unsigned>(loop[i]));
			indicies.push_back(static_cast<unsigned>(loop[i+1]));
		}
	}

	element.indexCount = static_cast<unsigned>(indicies.size());
	element.vertexCount = static_cast<unsigned>(verticies.size());

	elements.push_back(element);


	Mesh* mesh = new Mesh();
	mesh->Init("DebugHull", std::move(elements), std::move(verticies), std::move(indicies));
	return mesh;
}


struct WireShape
{
	virtual ~WireShape() = default;
	virtual void Draw(Renderer* aRenderer, Vector3f aPosition, Quaternion aRotation, const Vector4f& color) const = 0;
};

struct WireCapsule :public WireShape
{
	float radius = 1.0f;
	std::vector<Vector3f> verts;
	~WireCapsule() = default;
	WireCapsule(Vector3f aCenter0, Vector3f aCenter1, float aRadius) :radius(aRadius)
	{
		//create capsule verts points

		//b3GetSh
		float hh = (aCenter1 - aCenter0).Length() / 2.0f;
		Vector3f center = (aCenter1 + aCenter0) / 2.0f;
		//We also need to find the offset if we rotate from axis is not y-led
		// also assumes center0 is 0...
		//float h = 100.0f;

		

		const float& r = aRadius;
		const float N = 16;
		const float theta = Mathf::TwoPi / N;
		Vector3f p0 = { r, -hh, 0 };
		for (float steps = 1; steps <= N; steps++)
		{
			float x = r * Mathf::Cos(steps * theta);
			float z = r * Mathf::Sin(steps * theta);
			Vector3f p1 = { x, -hh, z };
			verts.push_back(p0);
			verts.push_back(p1);
			p0 = p1;
		}
		p0 = { r, hh, 0 };
		for (float steps = 1; steps <= N; steps++)
		{
			float x = r * Mathf::Cos(steps * theta);
			float z = r * Mathf::Sin(steps * theta);
			Vector3f p1 = { x, hh, z };
			verts.push_back(p0);
			verts.push_back(p1);
			p0 = p1;
		}

		//connectors
		{
			verts.push_back({r,-hh,0});
			verts.push_back({r,hh,0});

			verts.push_back({ 0,-hh,-r });
			verts.push_back({ 0,hh,-r });

			verts.push_back({ 0,-hh,r });
			verts.push_back({ 0,hh,r });

			verts.push_back({ -r,-hh,0 });
			verts.push_back({ -r,hh,0 });
		}

		//top cap
		{
			p0 = { r, hh, 0 };
			for (float steps = 1; steps <= N / 2; steps++)
			{
				float x = r * Mathf::Cos(steps * theta);
				float y = r * Mathf::Sin(steps * theta);
				Vector3f p1 = { x, hh + y, 0 };
				verts.push_back(p0);
				verts.push_back(p1);
				p0 = p1;
			}

			p0 = { 0, hh, r };
			for (float steps = 1; steps <= N / 2; steps++)
			{
				float z = r * Mathf::Cos(steps * theta);
				float y = r * Mathf::Sin(steps * theta);
				Vector3f p1 = { 0, hh + y, z };
				verts.push_back(p0);
				verts.push_back(p1);
				p0 = p1;
			}
		}

		//bottom cap
		{
			p0 = { r, -hh, 0 };
			for (float steps = 1; steps <= N / 2; steps++)
			{
				float x = r * Mathf::Cos(steps * theta);
				float y = r * Mathf::Sin(steps * theta);
				Vector3f p1 = { x, -hh - y, 0 };
				verts.push_back(p0);
				verts.push_back(p1);
				p0 = p1;
			}

			p0 = { 0, -hh, r };
			for (float steps = 1; steps <= N / 2; steps++)
			{
				float z = r * Mathf::Cos(steps * theta);
				float y = r * Mathf::Sin(steps * theta);
				Vector3f p1 = { 0, - hh - y, z };
				verts.push_back(p0);
				verts.push_back(p1);
				p0 = p1;
			}
		}



		//oddly rotated capsule
		auto dir = (aCenter1 - aCenter0).GetNormalized();
		if (dir.Dot(Vector3f::up) < .999f)
		{
			Quaternion current = Quaternion::LookAt(Vector3f::zero, Vector3f::up, Vector3f::forward);
			Quaternion target = Quaternion::LookAt(Vector3f::zero, dir);
			Quaternion rotate = target * Quaternion::Conjugate(current); //ALMOST why is it not correct though...
		//	rotate = rotate.Normalized();
			//Quaternion rotate = target;
		//	Quaternion rotate = current * Quaternion::Conjugate(target) ;
			//Quaternion rotate =  Quaternion::Conjugate(current) * target ; //NOPE
		//	Quaternion rotate =  Quaternion::Conjugate(target) * current; //NOPE
			for (size_t i = 0; i < verts.size(); i++)
			{
				verts[i] = verts[i] * rotate;
			}
		}

		for (size_t i = 0; i < verts.size(); i++)
		{
			verts[i] += center;
		}
		
	}
	void Draw(Renderer* aRenderer, Vector3f aPosition, Quaternion aRotation, const Vector4f& color) const override
	{
		for (size_t i = 0; i < verts.size() - 1; i += 2)
		{
			Vector3f p0 = verts[i] * aRotation + aPosition;
			Vector3f p1 = verts[i + 1] * aRotation + aPosition;
			aRenderer->DrawLine(p0, p1, color);
		}
	}
};


struct WireSphere :public WireShape
{
	float radius = 1.0f;
	~WireSphere() = default;
	WireSphere(float aRadius) :radius(aRadius)
	{ }
	void Draw(Renderer* aRenderer, Vector3f aPosition, Quaternion aRotation, const Vector4f& color) const override
	{
		aRotation;
		Vector3f p0 = aPosition;
		aRenderer->DrawSphere(p0, radius, color);
	}
};

struct WireHull :public WireShape
{
	std::vector<Vector3f> verts;

	~WireHull() = default;
	void Draw(Renderer* aRenderer, Vector3f aPosition, Quaternion aRotation, const Vector4f& color) const override
	{

		for (size_t i = 0; i < verts.size()-1; i+=2)
		{
			Vector3f p0 = verts[i] * aRotation + aPosition;
			Vector3f p1 = verts[i+1] *aRotation + aPosition;
			aRenderer->DrawLine(p0, p1, color);
		}
	}
};

struct WireMesh :public WireShape
{
	std::vector<Vector3f> verts;
	std::vector<unsigned> indices;

	~WireMesh() = default;
	void Draw(Renderer* aRenderer, Vector3f aPosition, Quaternion aRotation, const Vector4f& color) const override
	{

		for (size_t i = 0; i < indices.size() - 1; i += 3)
		{
			Vector3f p0 = verts[indices[i + 0]] * aRotation + aPosition;
			Vector3f p1 = verts[indices[i + 1]] * aRotation + aPosition;
			Vector3f p2 = verts[indices[i + 2]] * aRotation + aPosition;
			aRenderer->DrawLine(p0, p1, color);
			aRenderer->DrawLine(p1, p2, color);
			aRenderer->DrawLine(p2, p0, color);
		}
	}
};

static Vector3f HeightFieldSample(const b3HeightFieldData* hf, int row, int col)
{
	int index = row * hf->columnCount + col;
	float decoded = hf->minHeight + hf->heightScale * (float)b3GetHeightFieldCompressedHeights(hf)[index];
	b3Vec3 scale = hf->scale;
	Vector3f v;
	v.x = scale.x * (float)col;
	v.y = scale.y * decoded;
	v.z = scale.z * (float)row;
	return v;
}

WireShape* CreateWireHeightField(const b3HeightFieldData* heightField)
{

	WireMesh* wireShape = new WireMesh();

	for (int z = 0; z < heightField->rowCount; z++)
	{
		for (int x = 0; x < heightField->columnCount; x++)
		{
			wireShape->verts.push_back(HeightFieldSample(heightField, z, x));
		}
	}

	std::vector<unsigned> indices;
	int index = 0;
	for (int z = 0; z < heightField->rowCount - 1; z++)
	{
		for (int x = 0; x < heightField->columnCount - 1; x++)
		{
			//int index = x + z * N;
			indices.push_back(index);
			indices.push_back(index + heightField->columnCount - 1 + 1);
			indices.push_back(index + 1);

			indices.push_back(index + heightField->columnCount - 1 + 1);
			indices.push_back(index + heightField->columnCount - 1 + 2);
			indices.push_back(index + 1);
			index++;
		}
		index++;
	}

	wireShape->indices = std::move(indices);

	return wireShape;
}

WireShape* CreateWireHull(const b3HullData* hull)
{
	const b3Vec3* points = b3GetHullPoints(hull);
	const b3HullHalfEdge* edges = b3GetHullEdges(hull);
	const b3HullFace* faces = b3GetHullFaces(hull);
	const b3Plane* planes = b3GetHullPlanes(hull);
	if (!points || !edges || !faces || !planes)
	{
		//error
		return nullptr;
	}
	std::vector<Vector3f> verts;
	// Emit hull edges. This automatically prevents duplicates. No sorting needed.
	int pairCount = hull->edgeCount / 2;
	for (int i = 0; i < pairCount; i += 1)
	{
		uint8_t a = edges[2 * i + 0].origin;
		uint8_t c = edges[2 * i + 1].origin;
		Vector3f p0 = FromVec3(points[a]);
		Vector3f p1 = FromVec3(points[c]);
		verts.push_back(p0);
		verts.push_back(p1);
	}
	WireHull* wireHull = new WireHull();
	wireHull->verts = std::move(verts);
	return wireHull;
}

void DestroyShape(void* aShape, void* aContext)
{
	WireShape* mesh = (WireShape*)aShape;
	delete mesh;
	mesh = nullptr;
	aContext;

}

void* CreateShape(const b3DebugShape* aShape, void * aContext)
{
	auto type = aShape->type; aContext;
	switch (type)
	{
	case b3_capsuleShape:
	{
		const b3Capsule* capsule = aShape->capsule;
		WireCapsule* mesh = new WireCapsule(FromVec3(capsule->center1), FromVec3(capsule->center2), capsule->radius);
		return mesh;
	}
	case b3_compoundShape:
		break;
	case b3_heightShape:
	{

		const b3HeightFieldData* heightField = aShape->heightField;
		WireShape* mesh = CreateWireHeightField(heightField);
		return mesh;
	}
	case b3_hullShape:
	{
		const b3HullData* hull = aShape->hull;
		WireShape* mesh = CreateWireHull(hull);
		return mesh;
	}
	case b3_meshShape:
	{
		//aShape->mesh->data->;
		//WireShape* mesh = CreateWireHeightField(heightField);
		//return mesh;
		break;
	}
	case b3_sphereShape:
	{
		const b3Sphere* sphere = aShape->sphere;
		WireSphere* mesh = new WireSphere(sphere->radius);
		return mesh;
	}
	case b3_shapeTypeCount:
		break;
	default:
		break;
	}

	return nullptr;
}

void PhysicsWorld::Init(const PhysicsWorldDescription& aDesc, Renderer* aRenderer)
{
	aDesc;
	b3SetLengthUnitsPerMeter(100.0f);
	b3WorldDef def = b3DefaultWorldDef();



	def.workerCount = 4;
	def.gravity = { 0.f,-982.f,0.f };

	def.userDebugShapeContext = aRenderer;
	def.createDebugShape = CreateShape;
	def.destroyDebugShape = DestroyShape;
	
	myWorldId = b3CreateWorld(&def);
}


void DrawSphere(b3Vec3 p, float r, b3HexColor col, float alpha, void * ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = alpha;
	renderer->DrawSphere(FromVec3(p), r, color);
}

void DrawCapsule(b3Vec3 p0, b3Vec3 p1, float r, b3HexColor col, float alpha, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = alpha;
	renderer->DrawSphere(FromVec3(p0), r, color);
	renderer->DrawSphere(FromVec3(p1), r, color);
}

void DrawSegment(b3Vec3 p0, b3Vec3 p1, b3HexColor col, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = 1.0f;
	renderer->DrawLine(FromVec3(p0), FromVec3(p1), color);
}

void DrawBox(b3Vec3 e, b3WorldTransform transform, b3HexColor col ,void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = 1.0f;
	renderer->DrawBox(FromVec3(e), FromVec3(transform.p), FromQuat(transform.q), color);
}

void DrawBounds(b3AABB aabb, b3HexColor col, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = 1.0f;
	renderer->DrawAABB(FromVec3(aabb.lowerBound), FromVec3(aabb.upperBound), color);
}

void DrawString(b3Vec3 pos, const char* aString, b3HexColor col, void* ctx)
{
	pos; aString, col; ctx;
}

void DrawPoint(b3Vec3 p, float size, b3HexColor col, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = 1.0f;
	renderer->DrawSphere(FromVec3(p), size, color);
}

bool DrawShape(void* userShape, b3WorldTransform transform, b3HexColor col, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	Vector4f color = FromHexCol(col);
	color.w = 1.0f;

	((WireShape*)userShape)->Draw(renderer, FromVec3(transform.p), FromQuat(transform.q), color);
	
	return true;
}

void DrawTransform(b3WorldTransform transform, void* ctx)
{
	Renderer* renderer = static_cast<Renderer*>(ctx);
	renderer->DrawSphere(FromVec3(transform.p), 1.f);
}


void PhysicsWorld::DebugDraw(Renderer* aRenderer)
{
	b3DebugDraw draw = b3DefaultDebugDraw();
	draw.context = aRenderer;
	draw.DrawSphereFcn = DrawSphere;
	draw.DrawSegmentFcn = DrawSegment;
	draw.DrawBoxFcn = DrawBox;
	draw.DrawCapsuleFcn = DrawCapsule;
	draw.DrawBoundsFcn = DrawBounds;

	draw.DrawShapeFcn = DrawShape;
	draw.DrawTransformFcn = DrawTransform;
	draw.DrawPointFcn = DrawPoint;
	draw.DrawStringFcn = DrawString;
	draw.drawShapes = true;
	//draw.drawBounds = true;


	b3World_Draw(myWorldId, &draw, UINT64_MAX);
}

void PhysicsWorld::Update(float aDeltaTime)
{
	if (aDeltaTime > 0.0f)
	{
		b3World_Step(myWorldId, aDeltaTime, mySubSteps);
	}

	
	b3BodyEvents events = b3World_GetBodyEvents(myWorldId);
	for (int i = 0; i < events.moveCount; ++i)
	{
		const b3BodyMoveEvent* event = events.moveEvents + i;
		Entity* entity = static_cast<Entity*>(event->userData);

	

		Transform* transform = entity->GetTransform();
		assert(transform); // forgot to set user data?
		transform->myPosition = FromVec3(event->transform.p);
		transform->myRotation = FromQuat(event->transform.q);
		if (event->fellAsleep)
		{
			//SleepGameObject(gameObject);
		}
	}

	SensorEvent sensorEvent;

	b3SensorEvents sensorEvents = b3World_GetSensorEvents(myWorldId);
	for (int i = 0; i < sensorEvents.beginCount; ++i)
	{
		b3SensorBeginTouchEvent* beginTouch = sensorEvents.beginEvents + i;
		void* other = b3Shape_GetUserData(beginTouch->visitorShapeId);
		b3Filter filter = b3Shape_GetFilter(beginTouch->visitorShapeId);
		Entity* otherEntity = static_cast<Entity*>(other);
		Entity* sensorEntity = static_cast<Entity*>(b3Shape_GetUserData(beginTouch->sensorShapeId));
		sensorEvent.other = otherEntity;
		sensorEvent.categoryBit = FromBits(filter.categoryBits);
		sensorEntity->BeginSensorEvent(sensorEvent);
		
	}

	for (int i = 0; i < sensorEvents.endCount; ++i)
	{
		b3SensorEndTouchEvent* endTouch = sensorEvents.endEvents + i;
		if (b3Shape_IsValid(endTouch->visitorShapeId) && b3Shape_IsValid(endTouch->sensorShapeId))
		{
			void* visitorUserData = b3Shape_GetUserData(endTouch->visitorShapeId);
			void* sensorUserData = b3Shape_GetUserData(endTouch->sensorShapeId);

			if (visitorUserData && sensorUserData)
			{
				b3Filter filter = b3Shape_GetFilter(endTouch->visitorShapeId);
				Entity* otherEntity = static_cast<Entity*>(visitorUserData);
				Entity* sensorEntity = static_cast<Entity*>(b3Shape_GetUserData(endTouch->sensorShapeId));
				sensorEvent.other = otherEntity;
				sensorEvent.categoryBit = FromBits(filter.categoryBits);
				sensorEntity->EndSensorEvent(sensorEvent);
			}
		}
	}

	ContactEvent contactEvent;
	b3ContactEvents contactEvents = b3World_GetContactEvents(myWorldId);

	for (int i = 0; i < contactEvents.beginCount; ++i)
	{
		b3ContactBeginTouchEvent* beginTouch = contactEvents.beginEvents + i;
		Entity* entityA = static_cast<Entity*>(b3Shape_GetUserData(beginTouch->shapeIdA));
		Entity* entityB = static_cast<Entity*>(b3Shape_GetUserData(beginTouch->shapeIdB));
		b3Filter filterA = b3Shape_GetFilter(beginTouch->shapeIdA);
		b3Filter filterB = b3Shape_GetFilter(beginTouch->shapeIdB);

		contactEvent.other = entityB;
		contactEvent.categoryBit = FromBits(filterB.categoryBits);
		entityA->BeginContactEvent(contactEvent);

		contactEvent.other = entityA;
		contactEvent.categoryBit = FromBits(filterB.categoryBits);
		entityB->BeginContactEvent(contactEvent);
	}

}


BodyHandle PhysicsWorld::CreateBody(const BodyDescription& aDesc)
{
	b3BodyDef def = b3DefaultBodyDef();
	
	def.type = !aDesc.isDynamic ? b3_staticBody : (aDesc.isKinematic ? b3_kinematicBody : b3_dynamicBody);
	assert(aDesc.userData);
	def.userData = aDesc.userData;
	def.position = ToVec3(aDesc.position);
	def.rotation = ToQuat(aDesc.rotation);
	def.linearVelocity = ToVec3(aDesc.linearVelocity);
	def.isBullet = aDesc.isBullet;
	def.angularDamping = aDesc.angularDamping;
	def.gravityScale = aDesc.gravityScale;
	b3BodyId id = b3CreateBody(myWorldId, &def);
	return IdToHandle(id);
}

bool PhysicsWorld::IsValid(const BodyHandle& aHandle) const
{
	return b3Body_IsValid(HandleToId(aHandle));
}

void PhysicsWorld::RemoveBody(const BodyHandle& aHandle)
{
	b3DestroyBody(HandleToId(aHandle));
}

bool PhysicsWorld::Raycast(CommonUtilities::Vector3f aRayOrigin, CommonUtilities::Vector3f aRayTranslation, RaycastHit& outRayHit, int layerMask) const
{
	b3QueryFilter filter{};
	filter.categoryBits = static_cast<uint64_t>(-1); //set one or all? or none?
	filter.maskBits = static_cast<uint64_t>(layerMask);
	auto hit = b3World_CastRayClosest(myWorldId, ToVec3(aRayOrigin), ToVec3(aRayTranslation), filter);
	if (hit.hit)
	{
		outRayHit.point = FromVec3(hit.point);
		outRayHit.normal = FromVec3(hit.normal);
		outRayHit.userData = b3Shape_GetUserData(hit.shapeId);
	}
	return hit.hit;
}


struct OverlapContext
{
	std::vector<Entity*>* hits;
	unsigned hitCount = 0;
	bool excludeSensors = false;
};

bool MyOverlapCallback(b3ShapeId aShapeId, void* aContext)
{
	OverlapContext* context = static_cast<OverlapContext*>(aContext);
	if (context->excludeSensors && b3Shape_IsSensor(aShapeId))
	{
		return true;
	}
	Entity* entity = static_cast<Entity*>(b3Shape_GetUserData(aShapeId));
	context->hits->push_back(entity);
	context->hitCount++;
	return true;
}


bool PhysicsWorld::OverlapBox(Vector3f aCenter, Vector3f aExtents, Quaternion aRotation, std::vector<Entity*>& outHits) const
{
	b3ShapeProxy proxy;
	b3Vec3 corners[8];
	corners[0] = ToVec3(Vector3f{ aExtents.x, aExtents.y, aExtents.z } * aRotation);
	corners[1] = ToVec3(Vector3f{ aExtents.x, aExtents.y,-aExtents.z } * aRotation);
	corners[2] = ToVec3(Vector3f{ aExtents.x,-aExtents.y, aExtents.z } * aRotation);
	corners[3] = ToVec3(Vector3f{-aExtents.x, aExtents.y, aExtents.z } * aRotation);
	corners[4] = ToVec3(Vector3f{-aExtents.x,-aExtents.y,-aExtents.z } * aRotation);
	corners[5] = ToVec3(Vector3f{-aExtents.x,-aExtents.y, aExtents.z } * aRotation);
	corners[6] = ToVec3(Vector3f{-aExtents.x, aExtents.y,-aExtents.z } * aRotation);
	corners[7] = ToVec3(Vector3f{ aExtents.x,-aExtents.y,-aExtents.z } * aRotation);
	proxy.points = corners;
	proxy.count = 8;
	proxy.radius = 1;

	OverlapContext context
	{
		.hits = &outHits
	};
	
	b3QueryFilter filter = b3DefaultQueryFilter();
	//filter.maskBits
	b3World_OverlapShape(myWorldId, ToVec3(aCenter), &proxy, filter, MyOverlapCallback, &context);

	return context.hitCount > 0;
}


HeightMapData* PhysicsWorld::CreateHeightMap(const HeightMapDescription& aHeightMapDesc)
{
	b3HeightFieldDef def = { 0 };
	def.heights = aHeightMapDesc.heightData;
	def.countX = aHeightMapDesc.countX;
	def.countZ = aHeightMapDesc.countZ;
	def.scale = ToVec3(aHeightMapDesc.scale);
	def.globalMinimumHeight = aHeightMapDesc.globalMinimumHeight;
	def.globalMaximumHeight = aHeightMapDesc.globalMaximumHeight;

	b3HeightFieldData* hf = b3CreateHeightField(&def);

	return reinterpret_cast<HeightMapData*>(hf);
}

void PhysicsWorld::DestroyHeightMap(HeightMapData* aHeightMap)
{
	b3DestroyHeightField(reinterpret_cast<b3HeightFieldData*>(aHeightMap));
}

//ShapeHandle PhysicsWorld::CreateCube(BodyHandle aHandle, CommonUtilities::Vector3f aSize)
//{
//	
////	b3BoxHull box = b3MakeCubeHull(1.0f);
//	b3BoxHull box = b3MakeBoxHull(aSize.x * .5f, aSize.y * .5f, aSize.z * .5f);
//
//	b3ShapeDef shapeDef = b3DefaultShapeDef();
//	//shapeDef.
//	//default?
//	shapeDef.density = 1.0f;
//	shapeDef.baseMaterial.friction = 0.3f;
//
//	//LOG("Filter  cat {}", std::bitset<64>(shapeDef.filter.categoryBits).to_string());
//	//LOG("Filter mask {}", std::bitset<64>(shapeDef.filter.maskBits).to_string());
//
//	b3ShapeId id = b3CreateHullShape(HandleToId(aHandle), &shapeDef, &box.base);
//	return IdToHandle(id);
//}




