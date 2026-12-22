#include "CommonUtilities.pch.h"
#include "Frustum.h"

namespace CommonUtilities
{


    static void NormalizePlane(Vector4f& aPlane)
    {
        float   mag;
        mag = 1.0f / Mathf::Sqrt(aPlane.x * aPlane.x + aPlane.y * aPlane.y + aPlane.z * aPlane.z);
        aPlane.x *= mag;
        aPlane.y *= mag;
        aPlane.z *= mag;
        aPlane.w *= mag;
    }


    void Frustum::SetFromMatrix(const Matrix4f& aMatrix, bool aNormalize)
    {
        // Left clipping plane
        myPlanes[LEFT].x = aMatrix(1,4 ) + aMatrix(1,1);
        myPlanes[LEFT].y = aMatrix(2,4 ) + aMatrix(2,1);
        myPlanes[LEFT].z = aMatrix(3,4 ) + aMatrix(3,1);
        myPlanes[LEFT].w = aMatrix(4,4 ) + aMatrix(4,1);
        // Right clipping plane
        myPlanes[RIGHT].x = aMatrix(1,4) - aMatrix(1,1);
        myPlanes[RIGHT].y = aMatrix(2,4) - aMatrix(2,1);
        myPlanes[RIGHT].z = aMatrix(3,4) - aMatrix(3,1);
        myPlanes[RIGHT].w = aMatrix(4,4) - aMatrix(4,1);
        // Top clipping plane
        myPlanes[TOP].x = aMatrix(1,4) - aMatrix( 1, 2);
        myPlanes[TOP].y = aMatrix(2,4) - aMatrix( 2, 2);
        myPlanes[TOP].z = aMatrix(3,4) - aMatrix( 3, 2);
        myPlanes[TOP].w = aMatrix(4,4) - aMatrix( 4, 2);
        // Bottom clipping plane
        myPlanes[BOTTOM].x = aMatrix(1, 4) + aMatrix( 1,2);
        myPlanes[BOTTOM].y = aMatrix(2, 4) + aMatrix( 2,2);
        myPlanes[BOTTOM].z = aMatrix(3, 4) + aMatrix( 3,2);
        myPlanes[BOTTOM].w = aMatrix(4, 4) + aMatrix( 4,2);
        // Near clipping plane
        myPlanes[NEAR_].x = aMatrix(1, 3);
        myPlanes[NEAR_].y = aMatrix(2, 3);
        myPlanes[NEAR_].z = aMatrix(3, 3);
        myPlanes[NEAR_].w = aMatrix(4, 3);
        // Far clipping plane
        myPlanes[FAR_].x = aMatrix( 1,4) - aMatrix( 1, 3);
        myPlanes[FAR_].y = aMatrix( 2,4) - aMatrix( 2, 3);
        myPlanes[FAR_].z = aMatrix( 3,4) - aMatrix( 3, 3);
        myPlanes[FAR_].w = aMatrix( 4,4) - aMatrix( 4, 3);
        // Normalize the plane equations, if requested
        if (aNormalize == true)
        {
            NormalizePlane(myPlanes[0]);
            NormalizePlane(myPlanes[1]);
            NormalizePlane(myPlanes[2]);
            NormalizePlane(myPlanes[3]);
            NormalizePlane(myPlanes[4]);
            NormalizePlane(myPlanes[5]);
        }
    }

//void Frustum::SetFromMatrix2(const Matrix4f& aMatrix, bool aNormalize)
//{
//    // Left clipping plane
//    myPlanes[LEFT].x = aMatrix(1,4) + aMatrix(1,1);
//    myPlanes[LEFT].y = aMatrix(2,4) + aMatrix(2,1);
//    myPlanes[LEFT].z = aMatrix(3,4) + aMatrix(3,1);
//    myPlanes[LEFT].w = aMatrix(4,4) + aMatrix(4,1);
//    // Right clipping plane
//    myPlanes[RIGHT].x = aMatrix(1, 4) - aMatrix(1,1);
//    myPlanes[RIGHT].y = aMatrix(2, 4) - aMatrix(2,1);
//    myPlanes[RIGHT].z = aMatrix(3, 4) - aMatrix(3,1);
//    myPlanes[RIGHT].w = aMatrix(4, 4) - aMatrix(4,1);
//    // Top clipping plane
//    myPlanes[TOP].x = aMatrix(1,4) - aMatrix(1,2);
//    myPlanes[TOP].y = aMatrix(2,4) - aMatrix(2,2);
//    myPlanes[TOP].z = aMatrix(3,4) - aMatrix(3,2);
//    myPlanes[TOP].w = aMatrix(4,4) - aMatrix(4,2);
//    // Bottom clipping plane
//    myPlanes[BOTTOM].x = aMatrix(1,4) + aMatrix(1,2);
//    myPlanes[BOTTOM].y = aMatrix(2,4) + aMatrix(2,2);
//    myPlanes[BOTTOM].z = aMatrix(3,4) + aMatrix(3,2);
//    myPlanes[BOTTOM].w = aMatrix(4,4) + aMatrix(4,2);
//    // Near clipping plane
//    myPlanes[NEAR_].x = aMatrix(1,3);
//    myPlanes[NEAR_].y = aMatrix(2,3);
//    myPlanes[NEAR_].z = aMatrix(3,3);
//    myPlanes[NEAR_].w = aMatrix(4,3);
//    // Far clipping plane
//    myPlanes[FAR_].x = aMatrix(1,4) - aMatrix(1,3);
//    myPlanes[FAR_].y = aMatrix(2,4) - aMatrix(2,3);
//    myPlanes[FAR_].z = aMatrix(3,4) - aMatrix(3,3);
//    myPlanes[FAR_].w = aMatrix(4,4) - aMatrix(4,3);
//    // Normalize the plane equations, if requested
//    if (aNormalize == true)
//    {
//        NormalizePlane(myPlanes[0]);
//        NormalizePlane(myPlanes[1]);
//        NormalizePlane(myPlanes[2]);
//        NormalizePlane(myPlanes[3]);
//        NormalizePlane(myPlanes[4]);
//        NormalizePlane(myPlanes[5]);
//    }
//}

bool Frustum::Intersect(Vector4f aSphere) const
{
    //uehhh...
    for (size_t i = 0; i < 6; i++)
    {
        Vector3f planeNormal = myPlanes[i].ToXYZ();
        Vector3f sphereCenter = aSphere.ToXYZ();
        float d = planeNormal.Dot(sphereCenter) + myPlanes[i].w;
        if (d < -aSphere.w)
        {
            return false;
        }

    }

    return true;
}


bool Frustum::Intersect(AABB aAABB) const
{
    //https://gdbooks.gitbooks.io/3dcollisions/content/Chapter2/static_aabb_plane.html
    Vector3f aabbCenter = (aAABB.GetMax() + aAABB.GetMin()) * 0.5f; // AABB center
    Vector3f extents = aAABB.GetMax() - aabbCenter; //  extents
    for (size_t i = 0; i < 6; i++)
    {
        Vector3f planeNormal = myPlanes[i].ToXYZ();
        float r = extents.x * Mathf::Abs(planeNormal.x) + extents.y * Mathf::Abs(planeNormal.y) + extents.z * Mathf::Abs(planeNormal.z);
        float d = planeNormal.Dot(aabbCenter) + myPlanes[i].w;
        if (d < -r)
        {
            return false;
        }

    }

    return true;
}

void GetFrustumCornersWorldSpace(const Matrix4f& aProj, const Matrix4f& aView, std::vector<Vector4f>& outCorners)
{
    const auto inv = (aProj * aView).GetInverse();

    for (unsigned int x = 0; x < 2; ++x)
    {
        for (unsigned int y = 0; y < 2; ++y)
        {
            for (unsigned int z = 0; z < 2; ++z)
            {
                const Vector4f pt =
                    Vector4f(
                        2.0f * x - 1.0f,
                        2.0f * y - 1.0f,
                        2.0f * z - 1.0f,
                        1.0f) * inv;
                outCorners.push_back(pt / pt.w);
            }
        }
    }
}

}
