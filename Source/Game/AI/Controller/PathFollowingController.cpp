#include "PathFollowingController.h"

// Behöver deg2rad

#include "../../Components/Actor/NavMeshActor.h"
#include "ControllerUtils.h"
#include "Scene/Entity.h"


PathFollowingController::PathFollowingController() : Controller(eControllerType::PathFollowing)
{
}


void PathFollowingController::UpdateActorData(NavMeshActor& aNavmeshActor, const float aDeltaTime)
{
	Controller::UpdateActorData(aNavmeshActor, aDeltaTime);
	PathFollowingData& data = aNavmeshActor.myPathData;
	PathFollowingSettings& settings = aNavmeshActor.myPathSettings;

	if (data.Path.empty() || data.ReachedEnd)
	{
		return;
	}

	CommonUtilities::Vector3f actorPos = aNavmeshActor.GetEntity()->GetTransform()->myPosition;
	CommonUtilities::Vector3f futurePos = actorPos + (aNavmeshActor.GetVelocity().GetNormalized() * 25.f);

	CU::Vector3f prevSegmentStartPos = data.CurrentSegmentStartPos;
	GetClosestNormalPoint(futurePos, actorPos, data);

	if ((prevSegmentStartPos - data.CurrentSegmentStartPos).LengthSqr() > 1.f)
	{
		if (data.Path.size() > 2)
		{
			data.Path.erase(data.Path.begin());
		}
	}

	float distance = (data.NormalPos - futurePos).Length();
	if (distance > settings.PathWidth)
	{
		float futureScale = 0;
		if (data.CurrentIndex == data.Path.size() - 1) // This segment is our last
		{
			futureScale = 1.0f - 0.0f;// Mathf::InverseLerp(0.f, (data.CurrentSegmentEndPos - data.CurrentSegmentStartPos).LengthSqr(), (data.NormalPos - data.CurrentSegmentStartPos).LengthSqr());
			futureScale = std::clamp(futureScale, 0.0f, 1.0f);
		}

		CommonUtilities::Vector3f segmentDir = (data.CurrentSegmentEndPos - data.CurrentSegmentStartPos).GetNormalized();
		CommonUtilities::Vector3f futureTarget = data.NormalPos + (segmentDir * (settings.FutureTargetOffset * futureScale));

		CommonUtilities::Vector3f newTarget = data.Path.size() > 1 ? data.Path[1] : futureTarget;
		aNavmeshActor.SetTarget(newTarget);
		data.ShouldSteer = true;
	}
	else
	{
		data.ShouldSteer = false;
	}

	float distanceToEnd = (data.Path.back() - actorPos).Length();
	if (distanceToEnd < settings.DistanceToEnd)
	{
		aNavmeshActor.StopMovement();
		data.ShouldSteer = false;
		data.ReachedEnd = true;
		//printf("DONE!!! Total Segments: %i \n", static_cast<int>(data.Path.size()));
	}
}

CommonUtilities::Vector3f PathFollowingController::GetDesiredVelocity(const NavMeshActor& aNavmeshActor) const
{
	//detta är jacks pathfollowing tihi
	//if (aNavmeshActor.myPathData.Path.size() <= 0)
	//{
	//	return CU::Vector3f();
	//}

	//if (aNavmeshActor.myPathData.Path.size() > 1)
	//{
	//	CU::Vector3f dirToTarget = (aNavmeshActor.GetTarget() - aNavmeshActor.GetEntity()->GetTransform()->myPosition).GetNormalized();
	//	CU::Vector3f desiredVelocity = dirToTarget * aNavmeshActor.GetMaxSpeed();
	//	return desiredVelocity;
	//}
	//else
	//{
	//	CU::Vector3f targetOffset = aNavmeshActor.GetTarget() - aNavmeshActor.GetEntity()->GetTransform()->myPosition;
	//	float distance = targetOffset.LengthSqr();

	//	if (distance > 2000.0f)
	//	{
	//		float rampedSpeed = aNavmeshActor.GetMaxSpeed() * (distance / 200.f); //200 = HARDCODED SLOW DOWN DISTANCE
	//		float clippedSpeed = Mathf::Min(rampedSpeed, aNavmeshActor.GetMaxSpeed());
	//		CU::Vector3f desiredVelocity = (clippedSpeed / distance) * targetOffset;

	//		return desiredVelocity;
	//	}
	//	else
	//	{
	//		return CU::Vector3f();
	//	}
	//}

	const PathFollowingData& data = aNavmeshActor.myPathData;
	if (data.ShouldSteer)
	{
		return ControllerUtils::SeekDesiredVelocity(aNavmeshActor, aNavmeshActor.GetTarget());
	}

	return CommonUtilities::Vector3f();
}

CommonUtilities::Vector3f PathFollowingController::GetSteeringForce(const NavMeshActor& aNavmeshActor) const
{
	//detta är jacks pathfollowing tihi
	/*CU::Vector3f steeringForce = (GetDesiredVelocity(aNavmeshActor) - aNavmeshActor.GetVelocity());
	float maxForce = aNavmeshActor.GetMaxForce();

	if (steeringForce.LengthSqr() > maxForce * maxForce)
	{
		steeringForce = steeringForce.GetNormalized() * maxForce;
	}

	return steeringForce;*/

	const PathFollowingData& data = aNavmeshActor.myPathData;
	if (data.ShouldSteer)
	{
		return ControllerUtils::SeekSteeringForce(aNavmeshActor, aNavmeshActor.GetTarget());
	}

	return CommonUtilities::Vector3f();
}

void PathFollowingController::DrawDebug(Tga::DebugDrawer& aDebugDrawer, const NavMeshActor& aNavmeshActor)
{
	aDebugDrawer;
	aNavmeshActor;
	//Controller::DrawDebug(aDebugDrawer, aNavmeshActor);

	//CommonUtilities::Vector3f futurePos = aNavmeshActor.GetPos() + (aNavmeshActor.GetVelocity().GetNormalized() * 25.f);
	//aDebugDrawer.DrawCircle(futurePos.ToTga(), 5, { 1, 0, 0, 1 }); // Future pos red
	//aDebugDrawer.DrawCircle(aNavmeshActor.myPathData.NormalPos.ToTga(), 5, { 0, 0, 0, 1 }); // Normal pos black
	//aDebugDrawer.DrawCircle(aNavmeshActor.GetTarget().ToTga(), 5, { 1, 0, 1, 1 }); // Future target purple
}

CommonUtilities::Vector3f PathFollowingController::GetNormalPoint(CommonUtilities::Vector3f aFuturePos, CommonUtilities::Vector3f aCurrentSegmentStart, CommonUtilities::Vector3f aCurrentSegmentEnd)
{
	CommonUtilities::Vector3f startPos = aCurrentSegmentStart;
	CommonUtilities::Vector3f fromStartToFuture = aFuturePos - startPos; // A
	CommonUtilities::Vector3f fromStartToEnd = aCurrentSegmentEnd - startPos; // B

	float degree = std::acos((fromStartToFuture).GetNormalized().Dot(fromStartToEnd.GetNormalized()) / (fromStartToFuture.Length() * fromStartToEnd.Length()));
	float normalDistance = fromStartToFuture.Length() * std::cos(Mathf::DegToRad * degree);

	return startPos + (fromStartToEnd.GetNormalized() * normalDistance);
}

void PathFollowingController::GetClosestNormalPoint(const CommonUtilities::Vector3f& aFuturePos, const CommonUtilities::Vector3f& aNavmeshActorPos, PathFollowingData& outData)
{
	std::vector<CommonUtilities::Vector3f>& path = outData.Path;

	float closest = FLT_MAX;

	CommonUtilities::Vector3f prevEndSegmentPos = outData.CurrentSegmentEndPos;

	for (int i = 0; i < path.size() - 1; ++i)
	{
		CommonUtilities::Vector3f startSegmentPos = path[i];
		CommonUtilities::Vector3f endSegmentPos = path[i + 1];

		CommonUtilities::Vector3f startToEndDir = (endSegmentPos - startSegmentPos).GetNormalized();
		CommonUtilities::Vector3f endToStartDir = (startSegmentPos - endSegmentPos).GetNormalized();
		CommonUtilities::Vector3f futureToStartDir = (startSegmentPos - aFuturePos).GetNormalized();
		CommonUtilities::Vector3f futureToEndDir = (endSegmentPos - aFuturePos).GetNormalized();

		if (startToEndDir.Dot(futureToStartDir) > 0 || endToStartDir.Dot(futureToEndDir) > 0)
		{
			continue;
		}

		CommonUtilities::Vector3f normalPos = GetNormalPoint(aFuturePos, startSegmentPos, endSegmentPos);


		float distance = (normalPos - aNavmeshActorPos).Length();
		if (distance < closest)
		{
			closest = distance;
			outData.NormalPos = normalPos;
			outData.CurrentSegmentStartPos = startSegmentPos;
			outData.CurrentSegmentEndPos = endSegmentPos;
			outData.CurrentIndex = i + 1;
		}
	}

	CommonUtilities::Vector3f segmentDir = (outData.CurrentSegmentEndPos - outData.CurrentSegmentStartPos).GetNormalized();
	outData.FutureTarget = outData.NormalPos + (segmentDir * 25.f);
}