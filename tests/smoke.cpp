// Copyright 2026 ZaFREE
// a game like use of the libraries, prints PASS or what broke

#include "PxPhysicsAPI.h"

#include <cstdio>

using namespace physx;

#define CHECK( x ) do { if( !( x )) { printf( "FAIL line %d: %s\n", __LINE__, #x ); return 1; } } while( 0 )

int main()
{
	static PxDefaultAllocator alloc;
	static PxDefaultErrorCallback errors;

	PxFoundation *foundation = PxCreateFoundation( PX_PHYSICS_VERSION, alloc, errors );
	CHECK( foundation );
	PxPhysics *physics = PxCreatePhysics( PX_PHYSICS_VERSION, *foundation, PxTolerancesScale());
	CHECK( physics );
	CHECK( PxInitExtensions( *physics, nullptr ));

	PxDefaultCpuDispatcher *threads = PxDefaultCpuDispatcherCreate( 2 );
	PxSceneDesc desc( physics->getTolerancesScale());
	desc.gravity = PxVec3( 0, -9.81f, 0 );
	desc.cpuDispatcher = threads;
	desc.filterShader = PxDefaultSimulationFilterShader;
	PxScene *scene = physics->createScene( desc );
	CHECK( scene );

	PxMaterial *mat = physics->createMaterial( 0.5f, 0.5f, 0.1f );

	// a cooked triangle floor like a map, many triangles so the tree has levels
	const int side = 64;
	static PxVec3 verts[( side + 1 ) * ( side + 1 )];
	static PxU32 tris[side * side * 6];
	for( int z = 0; z <= side; z++ )
		for( int x = 0; x <= side; x++ )
			verts[z * ( side + 1 ) + x] = PxVec3( x * 0.625f - 20, 0, z * 0.625f - 20 );
	for( int z = 0, n = 0; z < side; z++ )
		for( int x = 0; x < side; x++ )
		{
			const PxU32 v = z * ( side + 1 ) + x;
			const PxU32 quad[6] = { v, v + side + 1, v + 1, v + 1, v + side + 1, v + side + 2 };
			for( PxU32 q : quad )
				tris[n++] = q;
		}
	PxTriangleMeshDesc md;
	md.points.count = ( side + 1 ) * ( side + 1 );
	md.points.stride = sizeof( PxVec3 );
	md.points.data = verts;
	md.triangles.count = side * side * 2;
	md.triangles.stride = 3 * sizeof( PxU32 );
	md.triangles.data = tris;
	const PxCookingParams cooking( physics->getTolerancesScale());
	PxTriangleMesh *mesh = PxCreateTriangleMesh( cooking, md, physics->getPhysicsInsertionCallback());
	CHECK( mesh );
	PxRigidStatic *ground = PxCreateStatic( *physics, PxTransform( PxIdentity ), PxTriangleMeshGeometry( mesh ), *mat );
	scene->addActor( *ground );

	PxRigidDynamic *box = PxCreateDynamic( *physics, PxTransform( PxVec3( 0, 3, 0 )), PxBoxGeometry( 0.5f, 0.5f, 0.5f ), *mat, 10.0f );
	PxRigidDynamic *arm = PxCreateDynamic( *physics, PxTransform( PxVec3( 5, 4, 0 )), PxCapsuleGeometry( 0.2f, 0.5f ), *mat, 10.0f );
	scene->addActor( *box );
	scene->addActor( *arm );
	PxD6Joint *joint = PxD6JointCreate( *physics, nullptr, PxTransform( PxVec3( 5, 5, 0 )), arm, PxTransform( PxVec3( 0, 1, 0 )));
	CHECK( joint );
	joint->setMotion( PxD6Axis::eSWING1, PxD6Motion::eFREE );

	// a walking player
	PxControllerManager *players = PxCreateControllerManager( *scene );
	PxCapsuleControllerDesc cd;
	cd.radius = 0.4f;
	cd.height = 1.0f;
	cd.position = PxExtendedVec3( -5, 2, 0 );
	cd.material = mat;
	PxController *player = players->createController( cd );
	CHECK( player );

	for( int i = 0; i < 360; i++ )
	{
		player->move( PxVec3( 0.005f, -0.08f, 0 ), 0.0001f, 1.0f / 120, PxControllerFilters());
		scene->simulate( 1.0f / 120 );
		scene->fetchResults( true );
	}

	const float y = box->getGlobalPose().p.y;
	CHECK( y > 0.4f && y < 0.6f );
	CHECK( player->getFootPosition().y > -0.2 && player->getFootPosition().y < 0.2 );
	CHECK( player->getPosition().x > -4.0 );
	CHECK(( arm->getGlobalPose().p - PxVec3( 5, 4, 0 )).magnitude() < 0.1f );

	PxRaycastBuffer hit;
	CHECK( scene->raycast( PxVec3( 0, 10, 0 ), PxVec3( 0, -1, 0 ), 100, hit ) && hit.block.actor == box );

	// every part of the floor answers a ray
	for( int i = 0; i < 100; i++ )
	{
		const PxVec3 from( float( i % 10 ) * 3.7f - 17, 10, float( i / 10 ) * 3.7f - 17 );
		PxRaycastBuffer down;
		CHECK( PxGeometryQuery::raycast( from, PxVec3( 0, -1, 0 ), PxTriangleMeshGeometry( mesh ), PxTransform( PxIdentity ), 100,
			PxHitFlag::eDEFAULT, 1, &hit.block ));
	}

	// the 64 bit scans that x86 lacks
	CHECK( PxLowestSetBitUnsafe( PxU64( 1 ) << 40 ) == 40 && PxHighestSetBitUnsafe( PxU64( 1 ) << 40 ) == 40 );
	CHECK( PxLowestSetBitUnsafe( PxU64( 6 )) == 1 && PxHighestSetBitUnsafe( PxU64( 6 )) == 2 );

	players->release();
	joint->release();
	scene->release();
	threads->release();
	mesh->release();
	PxCloseExtensions();
	physics->release();
	foundation->release();

	printf( "PASS %d bit, box at %.3f\n", int( sizeof( void * ) * 8 ), y );
	return 0;
}
