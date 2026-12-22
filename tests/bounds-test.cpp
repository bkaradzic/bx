/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/bounds.h>
#include <bx/math.h>
#include <bx/rng.h>

static bx::Cylinder makeCylinder(const bx::Vec3& _center, float _halfHeight, float _radius, const bx::Vec3& _axis = {0.0f, 1.0f, 0.0f})
{
	const bx::Vec3 half = bx::mul(_axis, _halfHeight);
	return { bx::sub(_center, half), bx::add(_center, half), _radius };
}

static bx::Capsule makeCapsule(const bx::Vec3& _center, float _halfHeight, float _radius, const bx::Vec3& _axis = {0.0f, 1.0f, 0.0f})
{
	const bx::Vec3 half = bx::mul(_axis, _halfHeight);
	return { bx::sub(_center, half), bx::add(_center, half), _radius };
}

static bx::Cone makeCone(const bx::Vec3& _base, float _height, float _radius, const bx::Vec3& _axis = {0.0f, 1.0f, 0.0f})
{
	return { _base, bx::add(_base, bx::mul(_axis, _height) ), _radius };
}

static bx::Plane makePlaneY(float _y)
{
	return { {0.0f, 1.0f, 0.0f}, -_y };
}

static bx::Obb makeObb(const bx::Vec3& _center, const bx::Vec3& _halfExtents)
{
	bx::Aabb aabb;
	bx::toAabb(aabb, _center, _halfExtents);
	bx::Obb obb;
	bx::toObb(obb, aabb);
	return obb;
}

TEST_CASE("toAabb from sphere", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, bx::Sphere{ {1.0f, 2.0f, 3.0f}, 0.5f });

	REQUIRE(bx::isEqual(aabb.min, { 0.5f, 1.5f, 2.5f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, { 1.5f, 2.5f, 3.5f}, 0.0001f) );
}

TEST_CASE("toAabb from cylinder", "[bounds]")
{
	const bx::Vec3 axis = bx::normalize(bx::Vec3{1.0f, 1.0f, 0.0f});
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f, axis);
	bx::Aabb aabb;
	bx::toAabb(aabb, cyl);

	REQUIRE(bx::isFinite(aabb.min.x) );
	REQUIRE(bx::isFinite(aabb.max.y) );
	REQUIRE(aabb.min.y <= -0.5f);
	REQUIRE(aabb.max.y >=  0.5f);
}

TEST_CASE("toAabb from triangle", "[bounds]")
{
	bx::Aabb aabb;
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f} };
	bx::toAabb(aabb, tri);
	REQUIRE(bx::isEqual(aabb.min, {0.0f, 0.0f, 0.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, {1.0f, 1.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("closestPoint on line", "[bounds]")
{
	const bx::Line line = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(line, {5.0f, 3.0f, 0.0f});
	REQUIRE(bx::isEqual(cp, {5.0f, 0.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("closestPoint on line segment", "[bounds]")
{
	const bx::LineSegment seg = { {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f} };

	REQUIRE(bx::isEqual(bx::closestPoint(seg, { 5.0f, 3.0f, 0.0f}), { 5.0f, 0.0f, 0.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(bx::closestPoint(seg, {-5.0f, 0.0f, 0.0f}), { 0.0f, 0.0f, 0.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(bx::closestPoint(seg, {15.0f, 0.0f, 0.0f}), {10.0f, 0.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("closestPoint on plane", "[bounds]")
{
	const bx::Plane plane = makePlaneY(0.0f);
	const bx::Vec3 cp = bx::closestPoint(plane, {3.0f, 5.0f, -2.0f});
	REQUIRE(bx::isEqual(cp, {3.0f, 0.0f, -2.0f}, 0.0001f) );
}

TEST_CASE("closestPoint on bx::Aabb", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	REQUIRE(bx::isEqual(bx::closestPoint(aabb, {0.5f, 0.5f, 0.5f}), {0.5f, 0.5f, 0.5f}, 0.0001f) );
	REQUIRE(bx::isEqual(bx::closestPoint(aabb, {2.0f, 0.0f, 0.0f}), {1.0f, 0.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("overlap bx::Aabb/bx::Vec3", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(aabb, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(aabb, bx::Vec3{2.0f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Aabb/bx::Aabb", "[bounds]")
{
	bx::Aabb a, b;
	bx::toAabb(a, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	bx::toAabb(b, {0.5f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(a, b) );

	bx::toAabb(b, {3.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(!bx::overlap(a, b) );
}

TEST_CASE("overlap bx::Aabb/bx::Sphere", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(aabb, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.5f }) );
	REQUIRE( bx::overlap(aabb, bx::Sphere{ {1.5f, 0.0f, 0.0f}, 1.0f }) );
	REQUIRE(!bx::overlap(aabb, bx::Sphere{ {3.0f, 0.0f, 0.0f}, 0.5f }) );
}

TEST_CASE("overlap bx::Aabb/bx::Plane", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(aabb, makePlaneY(0.0f) ) );
	REQUIRE(!bx::overlap(aabb, makePlaneY(5.0f) ) );
}

TEST_CASE("overlap bx::Sphere/bx::Sphere", "[bounds]")
{
	REQUIRE( bx::overlap(bx::Sphere{ {0.0f, 0.0f, 0.0f}, 1.0f }, bx::Sphere{ {1.0f, 0.0f, 0.0f}, 1.0f }) );
	REQUIRE(!bx::overlap(bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.5f }, bx::Sphere{ {3.0f, 0.0f, 0.0f}, 0.5f }) );
}

TEST_CASE("overlap bx::Sphere/bx::Plane", "[bounds]")
{
	REQUIRE( bx::overlap(bx::Sphere{ {0.0f, 0.0f, 0.0f}, 1.0f }, makePlaneY(0.0f) ) );
	REQUIRE(!bx::overlap(bx::Sphere{ {0.0f, 5.0f, 0.0f}, 1.0f }, makePlaneY(0.0f) ) );
}

TEST_CASE("overlap bx::Plane/bx::Plane", "[bounds]")
{
	const bx::Plane pY = makePlaneY(0.0f);
	const bx::Plane pX = { {1.0f, 0.0f, 0.0f}, 0.0f };
	REQUIRE(bx::overlap(pY, pX) );

	REQUIRE(!bx::overlap(pY, makePlaneY(5.0f) ) );
}

TEST_CASE("overlap bx::Aabb/bx::Capsule", "[bounds]")
{
	const bx::Aabb aabb = { {-10.0f, -0.5f, -0.5f}, {10.0f, 0.5f, 0.5f} };

	REQUIRE( bx::overlap(aabb, makeCapsule({9.0f, 0.0f, 0.0f}, 2.0f, 0.5f) ) );
	REQUIRE(!bx::overlap(aabb, makeCapsule({9.0f, 5.0f, 0.0f}, 2.0f, 0.5f) ) );

	REQUIRE( bx::overlap(aabb, bx::Capsule{ {9.0f, 1.0f, 0.0f}, {5.0f, 3.0f, 0.0f}, 0.6f }) );
	REQUIRE(!bx::overlap(aabb, bx::Capsule{ {9.0f, 1.0f, 0.0f}, {5.0f, 3.0f, 0.0f}, 0.4f }) );
	REQUIRE( bx::overlap(aabb, bx::Capsule{ {5.0f, 3.0f, 0.0f}, {9.0f, 1.0f, 0.0f}, 0.6f }) );

	REQUIRE( bx::overlap(aabb, bx::Capsule{ {9.0f, 2.5f, 0.0f}, {13.0f, -1.5f, 0.0f}, 0.8f }) );
	REQUIRE(!bx::overlap(aabb, bx::Capsule{ {9.0f, 2.5f, 0.0f}, {13.0f, -1.5f, 0.0f}, 0.6f }) );

	REQUIRE( bx::overlap(aabb, bx::Capsule{ {9.0f, 1.0f, 0.0f}, {9.0f, 1.0f, 0.0f}, 0.6f }) );
	REQUIRE(!bx::overlap(aabb, bx::Capsule{ {9.0f, 1.0f, 0.0f}, {9.0f, 1.0f, 0.0f}, 0.4f }) );
}

TEST_CASE("overlap bx::Capsule/bx::Sphere", "[bounds]")
{
	const bx::Capsule cap = makeCapsule({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE( bx::overlap(cap, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.1f }) );
	REQUIRE(!bx::overlap(cap, bx::Sphere{ {5.0f, 0.0f, 0.0f}, 0.1f }) );
}

TEST_CASE("overlap bx::Capsule/bx::Capsule", "[bounds]")
{
	const bx::Capsule a = makeCapsule({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	const bx::Capsule b = makeCapsule({0.8f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(bx::overlap(a, b) );

	const bx::Capsule c = makeCapsule({5.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(!bx::overlap(a, c) );
}

TEST_CASE("overlap bx::Obb/bx::Vec3", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(obb, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(obb, bx::Vec3{2.0f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Obb/bx::Sphere", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(obb, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.5f }) );
	REQUIRE(!bx::overlap(obb, bx::Sphere{ {5.0f, 0.0f, 0.0f}, 0.5f }) );
}

TEST_CASE("overlap bx::Obb/bx::Plane", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(obb, makePlaneY(0.0f) ) );
	REQUIRE(!bx::overlap(obb, makePlaneY(5.0f) ) );
}

TEST_CASE("overlap bx::Obb/bx::Obb", "[bounds]")
{
	const bx::Obb a = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	const bx::Obb c = makeObb({10.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	REQUIRE(!bx::overlap(a, c) );
}

TEST_CASE("overlap bx::Cylinder/bx::Vec3", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE( bx::overlap(cyl, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(cyl, bx::Vec3{5.0f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Cylinder/bx::Sphere", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE( bx::overlap(cyl, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.1f }) );
	REQUIRE(!bx::overlap(cyl, bx::Sphere{ {5.0f, 0.0f, 0.0f}, 0.1f }) );
}

TEST_CASE("overlap bx::Cylinder/bx::Plane", "[bounds]")
{
	const bx::Cylinder upright = makeCylinder({0.0f, 1.5f, 0.0f}, 1.0f, 0.5f);
	const bx::Plane ground = makePlaneY(0.0f);
	REQUIRE(!bx::overlap(upright, ground) ); // 0.5 above plane.

	const bx::Cylinder touching = makeCylinder({0.0f, 1.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE(bx::overlap(touching, ground) );

	const bx::Cylinder high = makeCylinder({0.0f, 10.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE(!bx::overlap(high, ground) );

	const bx::Cylinder sideways = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f, {1.0f, 0.0f, 0.0f});
	REQUIRE(bx::overlap(sideways, ground) ); // bx::Disk rim at y=+/-0.5.

	const bx::Cylinder nearAbove = makeCylinder({0.0f, 0.3f, 0.0f}, 2.0f, 0.5f, {1.0f, 0.0f, 0.0f});
	REQUIRE(bx::overlap(nearAbove, ground) );

	const bx::Cylinder farAbove = makeCylinder({0.0f, 1.0f, 0.0f}, 2.0f, 0.5f, {1.0f, 0.0f, 0.0f});
	REQUIRE(!bx::overlap(farAbove, ground) );

	const bx::Vec3 axis45 = bx::normalize(bx::Vec3{1.0f, 1.0f, 0.0f});
	const bx::Cylinder tilted = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f, axis45);
	REQUIRE(bx::overlap(tilted, ground) );

	const bx::Cylinder straddling = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(bx::overlap(straddling, ground) );
}

TEST_CASE("overlap bx::Cylinder/bx::Cylinder", "[bounds]")
{
	const bx::Cylinder a = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	const bx::Cylinder b = makeCylinder({0.8f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(bx::overlap(a, b) );

	const bx::Cylinder c = makeCylinder({5.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(!bx::overlap(a, c) );

	const bx::Cylinder d = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f, {1.0f, 0.0f, 0.0f});
	REQUIRE(bx::overlap(a, d) );

	const bx::Cylinder e = makeCylinder({0.9f, 0.0f, 0.0f}, 2.0f, 0.5f, {0.0f, 0.0f, 1.0f});
	REQUIRE(bx::overlap(a, e) );

	const bx::Cylinder f = makeCylinder({1.5f, 0.0f, 0.0f}, 2.0f, 0.5f, {0.0f, 0.0f, 1.0f});
	REQUIRE(!bx::overlap(a, f) );
}

TEST_CASE("overlap bx::Cylinder/bx::Capsule", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);

	const bx::Capsule cap = makeCapsule({0.8f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(bx::overlap(cyl, cap) );

	const bx::Capsule far = makeCapsule({5.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	REQUIRE(!bx::overlap(cyl, far) );

	const bx::Capsule perp = makeCapsule({0.0f, 0.0f, 0.0f}, 2.0f, 0.3f, {1.0f, 0.0f, 0.0f});
	REQUIRE(bx::overlap(cyl, perp) );
}

TEST_CASE("overlap bx::Cylinder/bx::Disk", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);

	const bx::Disk crossing = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, 0.8f };
	REQUIRE(bx::overlap(cyl, crossing) );

	const bx::Disk far = { {5.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 0.3f };
	REQUIRE(!bx::overlap(cyl, far) );
}

TEST_CASE("overlap bx::Cylinder/bx::Obb", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(cyl, obb) );

	const bx::Obb far = makeObb({5.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(!bx::overlap(cyl, far) );
}

TEST_CASE("overlap bx::Cone/bx::Vec3", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	REQUIRE( bx::overlap(cone, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(cone, bx::Vec3{5.0f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Cone/bx::Cylinder", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE(bx::overlap(cone, cyl) );

	const bx::Cylinder far = makeCylinder({5.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE(!bx::overlap(cone, far) );
}

TEST_CASE("overlap bx::Cone/bx::Capsule", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Capsule cap = makeCapsule({0.0f, 0.0f, 0.0f}, 1.0f, 0.3f);
	REQUIRE(bx::overlap(cone, cap) );

	const bx::Capsule far = makeCapsule({5.0f, 0.0f, 0.0f}, 1.0f, 0.3f);
	REQUIRE(!bx::overlap(cone, far) );
}

TEST_CASE("overlap bx::Cone/bx::Cone", "[bounds]")
{
	const bx::Cone a = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Cone b = makeCone({0.0f, 0.5f, 0.0f}, 2.0f, 1.0f);
	REQUIRE(bx::overlap(a, b) );

	const bx::Cone c = makeCone({5.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	REQUIRE(!bx::overlap(a, c) );

	const bx::Cone angleA = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Cone angleB = makeCone({0.5f, 0.5f, 0.0f}, 2.0f, 1.0f, {1.0f, 0.0f, 0.0f});
	REQUIRE(bx::overlap(angleA, angleB) );
}

TEST_CASE("overlap bx::Cone/bx::Disk", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Disk disk = { {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, 0.5f };
	REQUIRE(bx::overlap(cone, disk) );

	const bx::Disk far = { {5.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 0.5f };
	REQUIRE(!bx::overlap(cone, far) );
}

TEST_CASE("overlap bx::Cone/bx::Obb", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(cone, obb) );

	const bx::Obb far = makeObb({5.0f, 5.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(!bx::overlap(cone, far) );
}

TEST_CASE("overlap bx::Disk/bx::Vec3", "[bounds]")
{
	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f };

	REQUIRE( bx::overlap(disk, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE( bx::overlap(disk, bx::Vec3{0.5f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(disk, bx::Vec3{0.0f, 1.0f, 0.0f}) );
	REQUIRE(!bx::overlap(disk, bx::Vec3{2.0f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Disk/bx::Plane", "[bounds]")
{
	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f };

	const bx::Plane pX = { {1.0f, 0.0f, 0.0f}, 0.0f };
	REQUIRE(bx::overlap(disk, pX) );
}

TEST_CASE("overlap bx::Disk/bx::Disk", "[bounds]")
{
	const bx::Disk a = { {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f };
	const bx::Disk b = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, 1.0f };
	REQUIRE(bx::overlap(a, b) );
}

TEST_CASE("overlap bx::Disk/bx::Obb", "[bounds]")
{
	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f };
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(disk, obb) );

	const bx::Obb far = makeObb({5.0f, 5.0f, 5.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(!bx::overlap(disk, far) );
}

TEST_CASE("overlap bx::Triangle/bx::Vec3", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f} };

	REQUIRE( bx::overlap(tri, bx::Vec3{0.5f, 0.5f, 0.0f}) );
	REQUIRE(!bx::overlap(tri, bx::Vec3{5.0f, 5.0f, 0.0f}) );
	REQUIRE(!bx::overlap(tri, bx::Vec3{0.5f, 0.5f, 1.0f}) );
}

TEST_CASE("overlap bx::Triangle/bx::Sphere", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f} };

	REQUIRE( bx::overlap(tri, bx::Sphere{ {0.5f, 0.5f, 0.0f}, 0.1f }) );
	REQUIRE(!bx::overlap(tri, bx::Sphere{ {5.0f, 5.0f, 0.0f}, 0.1f }) );
}

TEST_CASE("overlap bx::Triangle/bx::Aabb", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {5.0f, 0.0f, 0.0f}, {0.0f, 5.0f, 0.0f} };
	bx::Aabb aabb;
	bx::toAabb(aabb, {20.0f, 20.0f, 20.0f}, {0.1f, 0.1f, 0.1f});
	REQUIRE(!bx::overlap(aabb, tri) );
}

TEST_CASE("intersect bx::Ray/bx::Sphere", "[bounds]")
{
	const bx::Sphere sphere = { {0.0f, 0.0f, 0.0f}, 1.0f };

	const bx::Ray hit = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	bx::Hit hitResult;
	REQUIRE(bx::intersect(hit, sphere, &hitResult) );
	REQUIRE(bx::isEqual(hitResult.pos, {-1.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Ray miss = { {-5.0f, 5.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, sphere) );
}

TEST_CASE("intersect bx::Ray/bx::Aabb", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	const bx::Ray hit = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::intersect(hit, aabb) );

	const bx::Ray miss = { {-5.0f, 5.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, aabb) );
}

TEST_CASE("intersect bx::Ray/bx::Plane", "[bounds]")
{
	const bx::Plane plane = makePlaneY(0.0f);

	const bx::Ray down = { {0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f} };
	bx::Hit hitResult;
	REQUIRE(bx::intersect(down, plane, &hitResult) );
	REQUIRE(bx::isEqual(hitResult.pos, {0.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Ray away = { {0.0f, -5.0f, 0.0f}, {0.0f, -1.0f, 0.0f} };
	REQUIRE(!bx::intersect(away, plane) );
}

TEST_CASE("intersect bx::Ray/bx::Cylinder", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Ray hit = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::intersect(hit, cyl) );

	const bx::Ray miss = { {-5.0f, 10.0f, 10.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, cyl) );
}

TEST_CASE("intersect bx::Ray/bx::Capsule", "[bounds]")
{
	const bx::Capsule cap = makeCapsule({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Ray hit = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::intersect(hit, cap) );

	const bx::Ray miss = { {-5.0f, 5.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, cap) );
}

TEST_CASE("intersect bx::Ray/bx::Cone", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Ray hit = { {-5.0f, 0.5f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::intersect(hit, cone) );

	const bx::Ray miss = { {-5.0f, 5.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, cone) );
}

TEST_CASE("intersect bx::Ray/bx::Triangle", "[bounds]")
{
	const bx::Triangle tri = { {-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, -1.0f, 0.0f} };

	const bx::Ray hit = { {0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f} };
	bx::Hit hitResult;
	REQUIRE(bx::intersect(hit, tri, &hitResult) );
	REQUIRE(bx::isEqual(hitResult.pos, {0.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Ray miss = { {5.0f, 5.0f, -5.0f}, {0.0f, 0.0f, 1.0f} };
	REQUIRE(!bx::intersect(miss, tri) );
}

TEST_CASE("intersect bx::Ray/bx::Obb", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	const bx::Ray hit = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::intersect(hit, obb) );

	const bx::Ray miss = { {-5.0f, 5.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(!bx::intersect(miss, obb) );
}

TEST_CASE("intersect bx::Ray/bx::Disk", "[bounds]")
{
	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, 1.0f };

	const bx::Ray hit = { {0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f} };
	bx::Hit hitResult;
	REQUIRE(bx::intersect(hit, disk, &hitResult) );
	REQUIRE(bx::isEqual(hitResult.pos, {0.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Ray miss = { {5.0f, 5.0f, -5.0f}, {0.0f, 0.0f, 1.0f} };
	REQUIRE(!bx::intersect(miss, disk) );
}

TEST_CASE("getCenter bx::Aabb", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {1.0f, 2.0f, 3.0f}, {0.5f, 0.5f, 0.5f});
	REQUIRE(bx::isEqual(bx::getCenter(aabb), {1.0f, 2.0f, 3.0f}, 0.0001f) );
}

TEST_CASE("getExtents bx::Aabb", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {2.0f, 3.0f, 4.0f});
	REQUIRE(bx::isEqual(bx::getExtents(aabb), {2.0f, 3.0f, 4.0f}, 0.0001f) );
}

TEST_CASE("calcAreaAabb", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	REQUIRE(bx::isEqual(bx::calcAreaAabb(aabb), 24.0f, 0.0001f) );
}

TEST_CASE("aabbExpand by factor", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	aabbExpand(aabb, 1.0f);
	REQUIRE(bx::isEqual(aabb.min, {-2.0f, -2.0f, -2.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, { 2.0f,  2.0f,  2.0f}, 0.0001f) );
}

TEST_CASE("aabbExpand by point", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	aabbExpand(aabb, bx::Vec3{5.0f, 0.0f, 0.0f});
	REQUIRE(aabb.max.x >= 5.0f - 0.0001f);
}

TEST_CASE("getPointAt bx::Ray", "[bounds]")
{
	const bx::Ray ray = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE(bx::isEqual(bx::getPointAt(ray, 3.0f), {3.0f, 0.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("getPointAt bx::LineSegment", "[bounds]")
{
	const bx::LineSegment seg = { {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f} };
	REQUIRE(bx::isEqual(bx::getPointAt(seg, 0.5f), {5.0f, 0.0f, 0.0f}, 0.0001f) );
}

TEST_CASE("overlap symmetry bx::Cylinder/bx::Capsule", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 0.5f);
	const bx::Capsule  cap = makeCapsule({0.8f, 0.0f, 0.0f}, 2.0f, 0.4f);
	REQUIRE(bx::overlap(cyl, cap) == bx::overlap(cap, cyl) );
}

TEST_CASE("overlap symmetry bx::Cone/bx::Cylinder", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Cylinder cyl = makeCylinder({0.5f, 0.0f, 0.0f}, 1.0f, 0.5f);
	REQUIRE(bx::overlap(cone, cyl) == bx::overlap(cyl, cone) );
}

TEST_CASE("overlap symmetry bx::Cylinder/bx::Obb", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.5f);
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(cyl, obb) == bx::overlap(obb, cyl) );
}

TEST_CASE("overlap symmetry bx::Cone/bx::Capsule", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Capsule cap = makeCapsule({0.5f, 0.0f, 0.0f}, 1.0f, 0.3f);
	REQUIRE(bx::overlap(cone, cap) == bx::overlap(cap, cone) );
}

TEST_CASE("overlap symmetry bx::Cone/bx::Obb", "[bounds]")
{
	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE(bx::overlap(cone, obb) == bx::overlap(obb, cone) );
}

TEST_CASE("overlap symmetry bx::Cylinder/bx::Plane", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.5f, 0.0f}, 1.0f, 0.5f);
	const bx::Plane plane = makePlaneY(0.0f);
	REQUIRE(bx::overlap(cyl, plane) == bx::overlap(plane, cyl) );
}

TEST_CASE("closestPoint bx::Triangle interior", "[bounds]")
{
	const bx::Triangle tri = { {100.0f, 1.0f, 0.0f}, {100.0f, 1.0f, 1.0f}, {-100.0f, 1.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {0.0f, 0.0f, 0.1f});
	REQUIRE(bx::isEqual(cp, {0.0f, 1.0f, 0.1f}, 2.0e-5f) );
}

TEST_CASE("closestPoint bx::Triangle edge AB", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {1.0f, -1.0f, 0.0f});
	REQUIRE(bx::isEqual(cp.y, 0.0f, 0.01f) );
	REQUIRE(cp.x >= -0.01f);
	REQUIRE(cp.x <=  2.01f);
}

TEST_CASE("closestPoint bx::Triangle edge AC", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {-1.0f, 1.0f, 0.0f});
	REQUIRE(bx::isEqual(cp.x, 0.0f, 0.01f) );
	REQUIRE(cp.y >= -0.01f);
	REQUIRE(cp.y <=  2.01f);
}

TEST_CASE("closestPoint bx::Triangle vertex A", "[bounds]")
{
	const bx::Triangle tri = { {100.0f, 1.0f, 0.0f}, {100.0f, 1.0f, 1.0f}, {-100.0f, 1.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {101.0f, 0.0f, -1.0f});
	REQUIRE(bx::isEqual(cp, {100.0f, 1.0f, 0.0f}, 2.0e-5f) );
}

TEST_CASE("closestPoint bx::Triangle vertex B", "[bounds]")
{
	const bx::Triangle tri = { {100.0f, 1.0f, 0.0f}, {100.0f, 1.0f, 1.0f}, {-100.0f, 1.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {101.0f, 0.0f, 2.0f});
	REQUIRE(bx::isEqual(cp, {100.0f, 1.0f, 1.0f}, 2.0e-5f) );
}

TEST_CASE("closestPoint bx::Triangle vertex C", "[bounds]")
{
	const bx::Triangle tri = { {100.0f, 1.0f, 0.0f}, {100.0f, 1.0f, 1.0f}, {-100.0f, 1.0f, 0.0f} };
	const bx::Vec3 cp = bx::closestPoint(tri, {-101.0f, 0.0f, 0.0f});
	REQUIRE(bx::isEqual(cp, {-100.0f, 1.0f, 0.0f}, 2.0e-5f) );
}

TEST_CASE("closestPoint bx::Triangle small near origin", "[bounds]")
{
	const bx::Triangle tri = {
		{-0.132395342f, -0.294095188f, -0.164812326f},
		{-0.126054004f, -0.283950001f, -0.159065604f},
		{-0.154956535f, -0.284792334f, -0.160523415f},
	};
	const bx::Vec3 cp = bx::closestPoint(tri, {0.0f, 0.0f, 0.0f});
	REQUIRE(bx::length(cp) < 1.0f);
}

TEST_CASE("closestPoint bx::Obb", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	const bx::Vec3 inside = bx::closestPoint(obb, {0.0f, 0.0f, 0.0f});
	REQUIRE(bx::isEqual(inside, {0.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Vec3 outside = bx::closestPoint(obb, {3.0f, 0.0f, 0.0f});
	REQUIRE(bx::isEqual(outside, {1.0f, 0.0f, 0.0f}, 0.001f) );

	const bx::Vec3 corner = bx::closestPoint(obb, {3.0f, 3.0f, 3.0f});
	REQUIRE(bx::isEqual(corner, {1.0f, 1.0f, 1.0f}, 0.001f) );
}

TEST_CASE("distance bx::Plane/bx::Vec3 signed", "[bounds]")
{
	const bx::Plane plane = makePlaneY(2.0f);

	REQUIRE(bx::isEqual(bx::distance(plane, {5.0f,  7.0f, 0.0f}),  5.0f, 0.0001f) );
	REQUIRE(bx::isEqual(bx::distance(plane, {5.0f, -3.0f, 0.0f}), -5.0f, 0.0001f) );
	REQUIRE(bx::isEqual(bx::distance(plane, {0.0f,  2.0f, 0.0f}),  0.0f, 0.0001f) );
}

TEST_CASE("intersectPlanes 3 orthogonal planes", "[bounds]")
{
	const bx::Plane pY = makePlaneY(2.0f);
	const bx::Plane pX = { {1.0f, 0.0f, 0.0f}, -3.0f };
	const bx::Plane pZ = { {0.0f, 0.0f, 1.0f}, -4.0f };

	const bx::Vec3 pt = intersectPlanes(pX, pY, pZ);
	REQUIRE(bx::isEqual(pt, {3.0f, 2.0f, 4.0f}, 0.001f) );
}

TEST_CASE("calcPlane from three vertices", "[bounds]")
{
	bx::Plane plane(bx::InitNone);
	bx::calcPlane(plane, {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f});

	REQUIRE(bx::isEqual(abs(plane.normal.z), 1.0f, 0.001f) );
	REQUIRE(bx::isEqual(abs(plane.dist), 0.0f, 0.001f) );
}

TEST_CASE("calcPlane from normal and point", "[bounds]")
{
	bx::Plane plane(bx::InitNone);
	bx::calcPlane(plane, {0.0f, 1.0f, 0.0f}, {0.0f, 5.0f, 0.0f});

	REQUIRE(bx::isEqual(plane.normal, {0.0f, 1.0f, 0.0f}, 0.001f) );
	REQUIRE(bx::isEqual(bx::distance(plane, {0.0f, 5.0f, 0.0f}), 0.0f, 0.001f) );
}

TEST_CASE("calcPlane from triangle", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f} };
	bx::Plane plane(bx::InitNone);
	bx::calcPlane(plane, tri.v0, tri.v1, tri.v2);

	REQUIRE(bx::isEqual(abs(plane.normal.y), 1.0f, 0.001f) );
}

TEST_CASE("getCenter bx::Triangle", "[bounds]")
{
	const bx::Triangle tri = { {0.0f, 0.0f, 0.0f}, {3.0f, 0.0f, 0.0f}, {0.0f, 3.0f, 0.0f} };
	const bx::Vec3 c = bx::getCenter(tri);
	REQUIRE(bx::isEqual(c, {1.0f, 1.0f, 0.0f}, 0.001f) );
}

TEST_CASE("overlap bx::Aabb/bx::Vec3 boundary", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {0.1f, 0.2f, 0.3f});

	const bx::Vec3 probes[] = {
		{-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f},
		{0.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
		{0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, 1.0f},
	};
	const bx::Vec3 halfSize = {0.1f, 0.2f, 0.3f};

	for (int32_t ii = 0; ii < 6; ++ii)
	{
		const bx::Vec3 inside = bx::mul(bx::mul(halfSize, probes[ii]), 0.99f);
		REQUIRE(bx::overlap(aabb, inside) );

		const bx::Vec3 outside = bx::mul(bx::mul(halfSize, probes[ii]), 1.01f);
		REQUIRE(!bx::overlap(aabb, outside) );
	}
}

TEST_CASE("overlap bx::Sphere/bx::Vec3 boundary", "[bounds]")
{
	const bx::Sphere sphere = { {0.0f, 0.0f, 0.0f}, 0.5f };

	REQUIRE( bx::overlap(sphere, bx::Vec3{0.495f, 0.0f, 0.0f}) );
	REQUIRE(!bx::overlap(sphere, bx::Vec3{0.505f, 0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Capsule/bx::Vec3 boundary", "[bounds]")
{
	const bx::Capsule cap = makeCapsule({0.0f, 0.0f, 0.0f}, 0.2f, 0.1f);

	REQUIRE( bx::overlap(cap, bx::Vec3{  0.0f,  0.0f, 0.0f}) );
	REQUIRE( bx::overlap(cap, bx::Vec3{0.099f,  0.2f, 0.0f}) );
	REQUIRE( bx::overlap(cap, bx::Vec3{0.099f, -0.2f, 0.0f}) );
	REQUIRE(!bx::overlap(cap, bx::Vec3{  0.0f,  0.5f, 0.0f}) );
	REQUIRE(!bx::overlap(cap, bx::Vec3{  0.5f,  0.0f, 0.0f}) );
}

TEST_CASE("overlap bx::Cylinder/bx::Vec3 boundary", "[bounds]")
{
	const bx::Cylinder cyl = makeCylinder({0.0f, 0.0f, 0.0f}, 0.2f, 0.1f);

	REQUIRE(bx::overlap(cyl, bx::Vec3{0.0f, 0.0f, 0.0f}) );
	REQUIRE( bx::overlap(cyl, bx::Vec3{0.0f, 0.19f, 0.0f}) );
	REQUIRE(!bx::overlap(cyl, bx::Vec3{0.0f, 0.5f, 0.0f}) );
	REQUIRE(!bx::overlap(cyl, bx::Vec3{0.5f, 0.0f, 0.0f}) );
}

TEST_CASE("bx::Aabb containment", "[bounds]")
{
	bx::Aabb outer, inner;
	bx::toAabb(outer, {0.0f, 0.0f, 0.0f}, {10.0f, 10.0f, 10.0f});
	bx::toAabb(inner, {0.0f, 0.0f, 0.0f}, {5.0f, 5.0f, 5.0f});

	REQUIRE(bx::overlap(outer, inner.min) );
	REQUIRE(bx::overlap(outer, inner.max) );
	REQUIRE(!bx::overlap(inner, outer.max) );
}

TEST_CASE("bx::Aabb union via aabbExpand", "[bounds]")
{
	bx::Aabb a;
	bx::toAabb(a, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	aabbExpand(a, bx::Vec3{5.0f, 5.0f, 5.0f});
	REQUIRE(bx::overlap(a, bx::Vec3{5.0f, 5.0f, 5.0f}) );
	REQUIRE(bx::overlap(a, bx::Vec3{0.0f, 0.0f, 0.0f}) );

	aabbExpand(a, bx::Vec3{-3.0f, -3.0f, -3.0f});
	REQUIRE(bx::overlap(a, bx::Vec3{-3.0f, -3.0f, -3.0f}) );
}

TEST_CASE("bx::Aabb translation", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	const bx::Vec3 offset = {10.0f, 0.0f, 0.0f};
	bx::Aabb translated;
	translated.min = bx::add(aabb.min, offset);
	translated.max = bx::add(aabb.max, offset);

	REQUIRE(bx::isEqual(bx::getCenter(translated), {10.0f, 0.0f, 0.0f}, 0.001f) );
	REQUIRE(bx::isEqual(bx::getExtents(translated), {1.0f, 1.0f, 1.0f}, 0.001f) );
}

TEST_CASE("intersect bx::Ray/bx::Aabb per-axis fractions", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	{
		const bx::Ray ray = { {1.1f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f} };
		bx::Hit hit;
		REQUIRE(bx::intersect(ray, aabb, &hit) );
		REQUIRE(bx::isEqual(hit.pos.x, 1.0f, 0.01f) );
	}

	{
		const bx::Ray ray = { {-1.1f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
		bx::Hit hit;
		REQUIRE(bx::intersect(ray, aabb, &hit) );
		REQUIRE(bx::isEqual(hit.pos.x, -1.0f, 0.01f) );
	}

	{
		const bx::Ray ray = { {0.0f, 1.1f, 0.0f}, {0.0f, -1.0f, 0.0f} };
		bx::Hit hit;
		REQUIRE(bx::intersect(ray, aabb, &hit) );
		REQUIRE(bx::isEqual(hit.pos.y, 1.0f, 0.01f) );
	}

	{
		const bx::Vec3 direction = {4.0f, -4.0f, 0.0f};
		const float expectedFraction = 0.123f;
		const bx::Vec3 expectedHit = {0.0f, 1.0f, 0.0f};
		const bx::Vec3 origin = bx::sub(expectedHit, bx::mul(direction, expectedFraction) );
		const bx::Ray ray = { origin, direction };
		bx::Hit hit;
		REQUIRE(bx::intersect(ray, aabb, &hit) );
		REQUIRE(bx::isEqual(hit.pos, expectedHit, 0.01f) );
	}
}

TEST_CASE("intersect bx::Ray/bx::Sphere fraction", "[bounds]")
{
	const bx::Sphere sphere = { {0.0f, 0.0f, 0.0f}, 1.0f };

	const bx::Ray ray = { {-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	bx::Hit hit;
	REQUIRE(bx::intersect(ray, sphere, &hit) );
	REQUIRE(bx::isEqual(hit.pos, {-1.0f, 0.0f, 0.0f}, 0.01f) );
	REQUIRE(bx::isEqual(hit.plane.dist, 4.0f, 0.01f) );
}

TEST_CASE("intersect bx::Ray/bx::Triangle edge hit", "[bounds]")
{
	const bx::Triangle tri = { {-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, -1.0f, 0.0f} };

	const bx::Ray ray = { {1.0f, -1.0f, -2.0f}, {0.0f, 0.0f, 1.0f} };
	REQUIRE(bx::intersect(ray, tri) );
}

TEST_CASE("intersect bx::Ray/bx::Triangle miss outside", "[bounds]")
{
	const bx::Triangle tri = { {-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, -1.0f, 0.0f} };

	const bx::Ray ray = { {2.0f, 0.0f, -2.0f}, {0.0f, 0.0f, 1.0f} };
	REQUIRE(!bx::intersect(ray, tri) );
}

TEST_CASE("intersect bx::Ray/bx::Capsule multi-direction", "[bounds]")
{
	const bx::Capsule cap = makeCapsule({0.0f, 0.0f, 0.0f}, 0.5f, 0.5f);

	REQUIRE( bx::intersect(bx::Ray{ {0.0f, 0.0f, -2.0f}, { 0.0f, 0.0f, 1.0f} }, cap) );
	REQUIRE( bx::intersect(bx::Ray{ {2.0f, 0.0f,  0.0f}, {-1.0f, 0.0f, 0.0f} }, cap) );
	REQUIRE(!bx::intersect(bx::Ray{ {2.0f, 0.0f, -2.0f}, { 0.0f, 0.0f, 1.0f} }, cap) );
}

TEST_CASE("degenerate bx::Capsule acts as bx::Sphere", "[bounds]")
{
	const bx::Capsule cap = { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 1.0f };
	const bx::Sphere sphere = { {0.0f, 0.0f, 0.0f}, 1.0f };

	REQUIRE(bx::overlap(cap, bx::Vec3{0.5f, 0.0f, 0.0f}) == bx::overlap(sphere, bx::Vec3{0.5f, 0.0f, 0.0f}) );
	REQUIRE(bx::overlap(cap, bx::Vec3{1.5f, 0.0f, 0.0f}) == bx::overlap(sphere, bx::Vec3{1.5f, 0.0f, 0.0f}) );

}

TEST_CASE("calcMaxBoundingSphere", "[bounds]")
{
	const bx::Vec3 verts[] = {
		{-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
		{-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f},
		{-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
		{-1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
	};

	bx::Sphere sphere;
	bx::calcMaxBoundingSphere(sphere, verts, 8, sizeof(bx::Vec3) );

	REQUIRE(bx::length(sphere.center) < 0.1f);

	REQUIRE(sphere.radius >= 1.73f - 0.01f);
	REQUIRE(sphere.radius <= 1.74f + 0.01f);
}

TEST_CASE("calcMinBoundingSphere", "[bounds]")
{
	const bx::Vec3 verts[] = {
		{-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
		{-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f},
		{-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
		{-1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
	};

	bx::Sphere sphere;
	bx::calcMinBoundingSphere(sphere, verts, 8, sizeof(bx::Vec3) );

	for (int32_t ii = 0; ii < 8; ++ii)
	{
		REQUIRE(bx::overlap(sphere, verts[ii]) );
	}

	REQUIRE(sphere.radius >= 1.73f - 0.05f);
}

TEST_CASE("calcMinBoundingSphere far from origin", "[bounds]")
{
	const bx::Vec3 verts[] = {
		{10000000.0f - 10.0f, 0.0f, 0.0f},
		{10000000.0f + 10.0f, 0.0f, 0.0f},
		{10000000.0f + 11.0f, 0.0f, 0.0f},
	};

	bx::Sphere sphere;
	bx::calcMinBoundingSphere(sphere, verts, BX_COUNTOF(verts), sizeof(bx::Vec3) );

	for (uint32_t ii = 0; ii < BX_COUNTOF(verts); ++ii)
	{
		REQUIRE(bx::distanceSq(sphere.center, verts[ii]) <= bx::square(sphere.radius) );
	}
}

TEST_CASE("calcObb from cube vertices", "[bounds]")
{
	const bx::Vec3 verts[] = {
		{-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
		{-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f},
		{-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
		{-1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
	};

	bx::Obb obb;
	calcObb(obb, verts, 8, sizeof(bx::Vec3) );

	for (int32_t ii = 0; ii < 8; ++ii)
	{
		REQUIRE(bx::overlap(obb, verts[ii]) );
	}
}

TEST_CASE("toObb from bx::Aabb round-trip", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, {1.0f, 2.0f, 3.0f}, {0.5f, 1.0f, 1.5f});

	bx::Obb obb;
	bx::toObb(obb, aabb);

	REQUIRE(bx::overlap(obb, bx::getCenter(aabb) ) );
	REQUIRE(bx::overlap(obb, aabb.min) );
	REQUIRE(bx::overlap(obb, aabb.max) );
}

TEST_CASE("toAabb from bx::Obb", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 2.0f, 3.0f});
	bx::Aabb aabb;
	bx::toAabb(aabb, obb);

	REQUIRE(bx::isEqual(bx::getCenter(aabb), {0.0f, 0.0f, 0.0f}, 0.01f) );
	const bx::Vec3 ext = bx::getExtents(aabb);
	REQUIRE(ext.x >= 1.0f - 0.01f);
	REQUIRE(ext.y >= 2.0f - 0.01f);
	REQUIRE(ext.z >= 3.0f - 0.01f);
}

TEST_CASE("toAabb from vertex cloud", "[bounds]")
{
	const bx::Vec3 verts[] = {
		{-2.0f, 0.0f, 0.0f},
		{ 3.0f, 0.0f, 0.0f},
		{ 0.0f, -1.0f, 0.0f},
		{ 0.0f,  4.0f, 0.0f},
		{ 0.0f, 0.0f, -5.0f},
		{ 0.0f, 0.0f,  6.0f},
	};

	bx::Aabb aabb;
	bx::toAabb(aabb, verts, 6, sizeof(bx::Vec3) );

	REQUIRE(bx::isEqual(aabb.min, {-2.0f, -1.0f, -5.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, { 3.0f,  4.0f,  6.0f}, 0.0001f) );
}

TEST_CASE("overlap parallel", "[bounds]")
{
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
	REQUIRE( bx::overlap(obb, obb) );
	REQUIRE( bx::overlap(obb, makeObb({1.5f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}) ) );
	REQUIRE( bx::overlap(obb, makeObb({1.5f, 1.5f, 1.5f}, {1.0f, 1.0f, 1.0f}) ) );
	REQUIRE(!bx::overlap(obb, makeObb({2.1f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}) ) );
	REQUIRE( bx::overlap(obb, bx::Aabb{ {0.5f, 0.5f, 0.5f}, {3.0f, 3.0f, 3.0f} }) );

	const bx::Triangle triangle = { {-5.0f, 0.5f, -5.0f}, {5.0f, 0.5f, -5.0f}, {-5.0f, 0.5f, 5.0f} };
	REQUIRE( bx::overlap(triangle, bx::Aabb{ {-1.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f} }) );
	REQUIRE(!bx::overlap(triangle, bx::Aabb{ {-1.0f, 0.6f, -1.0f}, {0.0f, 1.0f, 0.0f} }) );
	REQUIRE( bx::overlap(triangle, triangle) );
	REQUIRE( bx::overlap(triangle, makePlaneY(0.5f) ) );
	REQUIRE(!bx::overlap(triangle, makePlaneY(0.6f) ) );

	REQUIRE( bx::overlap(makePlaneY(1.0f), makePlaneY(1.0f) ) );
	REQUIRE( bx::overlap(makePlaneY(1.0f), bx::Plane{ {0.0f, -1.0f, 0.0f}, 1.0f }) );
	REQUIRE(!bx::overlap(makePlaneY(1.0f), makePlaneY(2.0f) ) );

	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f };
	REQUIRE( bx::overlap(disk, bx::Disk{ {1.5f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f }) );
	REQUIRE(!bx::overlap(disk, bx::Disk{ {2.1f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f }) );
	REQUIRE(!bx::overlap(disk, bx::Disk{ {0.0f, 0.1f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.0f }) );
	REQUIRE( bx::overlap(disk, makePlaneY(0.0f) ) );
	REQUIRE(!bx::overlap(disk, makePlaneY(0.1f) ) );

	const bx::Cylinder cylinder = makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 1.0f);
	REQUIRE( bx::overlap(cylinder, cylinder) );
	REQUIRE( bx::overlap(cylinder, disk) );
	REQUIRE( bx::overlap(cylinder, makeCylinder({0.0f, 1.9f, 0.0f}, 1.0f, 1.0f) ) );
	REQUIRE(!bx::overlap(cylinder, makeCylinder({0.0f, 2.1f, 0.0f}, 1.0f, 1.0f) ) );

	const bx::Cone cone = { {0.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f}, 1.0f };
	REQUIRE( bx::overlap(cone, cone) );
	REQUIRE( bx::overlap(cone, bx::Vec3{0.9f,  0.1f, 0.0f}) );
	REQUIRE(!bx::overlap(cone, bx::Vec3{0.9f,  1.0f, 0.0f}) );
	REQUIRE(!bx::overlap(cone, bx::Vec3{0.0f, -0.1f, 0.0f}) );
}

TEST_CASE("overlap bx::Capsule/bx::Plane", "[bounds]")
{
	const bx::Plane plane = makePlaneY(0.0f);
	REQUIRE(!bx::overlap(plane, bx::Capsule{ {0.0f,  0.5f, 0.0f}, {1.0f, 0.5f, 0.0f}, 0.4f }) );
	REQUIRE( bx::overlap(plane, bx::Capsule{ {0.0f,  0.5f, 0.0f}, {1.0f, 0.5f, 0.0f}, 0.6f }) );
	REQUIRE( bx::overlap(plane, bx::Capsule{ {0.0f, -2.0f, 0.0f}, {1.0f, 2.0f, 0.0f}, 0.1f }) );
}

TEST_CASE("overlap degenerate", "[bounds]")
{
	const bx::Capsule ball = { {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 0.5f };
	REQUIRE( bx::overlap(ball, ball) );
	REQUIRE( bx::overlap(ball, makeCapsule({0.9f, 0.0f, 0.0f}, 2.0f, 0.5f) ) );
	REQUIRE( bx::overlap(makeCapsule({0.9f, 0.0f, 0.0f}, 2.0f, 0.5f), ball) );
	REQUIRE(!bx::overlap(ball, makeCapsule({1.1f, 0.0f, 0.0f}, 2.0f, 0.5f) ) );

	const bx::Obb flat = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f});
	REQUIRE( bx::overlap(flat, bx::Vec3{0.5f, 0.0f, 0.5f}) );
	REQUIRE(!bx::overlap(flat, bx::Vec3{0.5f, 1.0f, 0.5f}) );
	REQUIRE( bx::overlap(flat, makeObb({0.0f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}) ) );
	REQUIRE(!bx::overlap(flat, makeObb({0.0f, 1.5f, 0.0f}, {1.0f, 1.0f, 1.0f}) ) );

	const bx::Triangle lines[] =
	{
		{ {-2.0f, 0.0f, 0.0f}, { 2.0f, 0.0f, 0.0f}, { 1.0f, 0.0f, 0.0f} },
		{ {-2.0f, 0.0f, 0.0f}, { 1.0f, 0.0f, 0.0f}, { 2.0f, 0.0f, 0.0f} },
		{ {-2.0f, 0.0f, 0.0f}, { 2.0f, 0.0f, 0.0f}, { 2.0f, 0.0f, 0.0f} },
		{ {-2.0f, 0.0f, 0.0f}, {-2.0f, 0.0f, 0.0f}, { 2.0f, 0.0f, 0.0f} },
	};

	for (const bx::Triangle& line : lines)
	{
		REQUIRE( bx::overlap(line, bx::Sphere{ {1.5f, 0.9f, 0.0f}, 1.0f }) );
		REQUIRE(!bx::overlap(line, bx::Sphere{ {1.5f, 1.1f, 0.0f}, 1.0f }) );
		REQUIRE( bx::overlap(line, makeCylinder({1.5f, 0.0f, 0.9f}, 1.0f, 1.0f) ) );
		REQUIRE(!bx::overlap(line, makeCylinder({1.5f, 0.0f, 1.1f}, 1.0f, 1.0f) ) );
		REQUIRE( bx::overlap(line, bx::Aabb{ {1.4f, -0.1f, -0.1f}, {1.6f, 0.1f, 0.1f} }) );
		REQUIRE(!bx::overlap(line, bx::Aabb{ {1.4f,  0.1f, -0.1f}, {1.6f, 0.2f, 0.1f} }) );
	}

	const bx::Triangle point = { {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	REQUIRE( bx::overlap(point, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 1.1f }) );
	REQUIRE(!bx::overlap(point, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.9f }) );
}

static bx::Vec3 nearest(const bx::Vec3& _center, float _radius, const bx::Vec3& _pos)
{
	const bx::Vec3 dir = bx::sub(_pos, _center);
	const float    len = bx::length(dir);
	return len <= _radius ? _pos : bx::mad(dir, _radius/len, _center);
}

static bx::Vec3 nearest(const bx::Sphere& _sphere, const bx::Vec3& _pos)
{
	return nearest(_sphere.center, _sphere.radius, _pos);
}

static bx::Vec3 nearest(const bx::Capsule& _capsule, const bx::Vec3& _pos)
{
	return nearest(bx::closestPoint(bx::LineSegment{ _capsule.pos, _capsule.end }, _pos), _capsule.radius, _pos);
}

static bx::Vec3 nearest(const bx::Aabb& _aabb, const bx::Vec3& _pos)
{
	return bx::clamp(_pos, _aabb.min, _aabb.max);
}

static bx::Vec3 nearest(const bx::Obb& _obb, const bx::Vec3& _pos)
{
	const bx::Vec3 center = bx::load<bx::Vec3>(&_obb.mtx[12]);
	bx::Vec3 result = center;

	for (uint32_t ii = 0; ii < 3; ++ii)
	{
		const bx::Vec3 axis = bx::load<bx::Vec3>(&_obb.mtx[ii*4]);
		result = bx::mad(axis, bx::clamp(bx::dot(bx::sub(_pos, center), axis)/bx::dot(axis, axis), -1.0f, 1.0f), result);
	}

	return result;
}

static bx::Vec3 nearest(const bx::Plane& _plane, const bx::Vec3& _pos)
{
	return bx::nms(_plane.normal, bx::distance(_plane, _pos), _pos);
}

static bx::Vec3 nearest(const bx::Disk& _disk, const bx::Vec3& _pos)
{
	return nearest(_disk.center, _disk.radius, bx::nms(_disk.normal, bx::dot(_disk.normal, bx::sub(_pos, _disk.center) ), _pos) );
}

static bx::Vec3 nearest(const bx::Triangle& _triangle, const bx::Vec3& _pos)
{
	const bx::Vec3 v[]    = { _triangle.v0, _triangle.v1, _triangle.v2 };
	const bx::Vec3 normal = bx::normalize(bx::cross(bx::sub(v[1], v[0]), bx::sub(v[2], v[0]) ) );
	bx::Vec3 result       = bx::nms(normal, bx::dot(normal, bx::sub(_pos, v[0]) ), _pos);

	bool  inside  = true;
	float closest = bx::kFloatInfinity;
	bx::Vec3 edge = result;

	for (uint32_t ii = 0; ii < 3; ++ii)
	{
		const bx::LineSegment line = { v[ii], v[(ii + 1)%3] };
		inside &= 0.0f <= bx::dot(normal, bx::cross(bx::sub(line.end, line.pos), bx::sub(result, line.pos) ) );

		const bx::Vec3 pos  = bx::closestPoint(line, _pos);
		const float    dist = bx::distance(pos, _pos);

		if (dist < closest)
		{
			closest = dist;
			edge    = pos;
		}
	}

	return inside ? result : edge;
}

template<typename Ty>
static bx::Vec3 nearestAround(const Ty& _shape, const bx::Vec3& _pos, float _endRadius)
{
	const float    len    = bx::distance(_shape.pos, _shape.end);
	const bx::Vec3 axis   = bx::normalize(bx::sub(_shape.end, _shape.pos) );
	const float    along  = bx::dot(axis, bx::sub(_pos, _shape.pos) );
	const bx::Vec3 radial = bx::sub(_pos, bx::mad(axis, along, _shape.pos) );
	const float    radius = bx::length(radial);

	const bx::Vec3 pos = { along, radius, 0.0f };
	bx::Vec3 result    = pos;

	if (0.0f > along
	||  len  < along
	||  radius > bx::lerp(_shape.radius, _endRadius, along/len) )
	{
		const bx::Vec3 bottom = bx::closestPoint(bx::LineSegment{ {0.0f, 0.0f, 0.0f}, {0.0f, _shape.radius, 0.0f} }, pos);
		const bx::Vec3 side   = bx::closestPoint(bx::LineSegment{ {0.0f, _shape.radius, 0.0f}, {len, _endRadius, 0.0f} }, pos);
		const bx::Vec3 top    = bx::closestPoint(bx::LineSegment{ {len,  0.0f, 0.0f}, {len, _endRadius, 0.0f} }, pos);

		result = bx::distance(pos, bottom) < bx::distance(pos, side) ? bottom : side;
		result = bx::distance(pos, top)    < bx::distance(pos, result) ? top  : result;
	}

	return bx::mad(radial, bx::divSafe(result.y, radius), bx::mad(axis, result.x, _shape.pos) );
}

static bx::Vec3 nearest(const bx::Cylinder& _cylinder, const bx::Vec3& _pos)
{
	return nearestAround(_cylinder, _pos, _cylinder.radius);
}

static bx::Vec3 nearest(const bx::Cone& _cone, const bx::Vec3& _pos)
{
	return nearestAround(_cone, _pos, 0.0f);
}

static float randomIn(bx::RngMwc& _rng, float _min, float _max)
{
	return bx::lerp(_min, _max, bx::frnd(&_rng) );
}

static bx::Vec3 randomVec3(bx::RngMwc& _rng, float _scale)
{
	const float xx = randomIn(_rng, -_scale, _scale);
	const float yy = randomIn(_rng, -_scale, _scale);
	const float zz = randomIn(_rng, -_scale, _scale);
	return { xx, yy, zz };
}

static bx::Vec3 randomDir(bx::RngMwc& _rng)
{
	return 0 == (_rng.gen() & 1)
		? bx::Vec3{0.0f, 1.0f, 0.0f}
		: bx::normalize(bx::add(randomVec3(_rng, 1.0f), {0.0f, 0.0f, 1.01f}) )
		;
}

static void randomShape(bx::RngMwc& _rng, bx::Sphere& _outShape)
{
	_outShape = { randomVec3(_rng, 2.0f), randomIn(_rng, 0.2f, 1.5f) };
}

static void randomShape(bx::RngMwc& _rng, bx::Aabb& _outShape)
{
	const bx::Vec3 center  = randomVec3(_rng, 2.0f);
	const bx::Vec3 extents = bx::add(bx::abs(randomVec3(_rng, 2.0f) ), bx::Vec3(0.1f) );
	_outShape = { bx::sub(center, extents), bx::add(center, extents) };
}

static void randomShape(bx::RngMwc& _rng, bx::Obb& _outShape)
{
	const bx::Vec3 center   = randomVec3(_rng, 2.0f);
	const bx::Vec3 extents  = bx::add(bx::abs(randomVec3(_rng, 2.0f) ), bx::Vec3(0.1f) );
	const bx::Vec3 rotation = 0 == (_rng.gen() & 1) ? bx::Vec3(0.0f) : randomVec3(_rng, bx::kPi);

	bx::mtxSRT(_outShape.mtx
		, extents.x,  extents.y,  extents.z
		, rotation.x, rotation.y, rotation.z
		, center.x,   center.y,   center.z
		);
}

static void randomShape(bx::RngMwc& _rng, bx::Disk& _outShape)
{
	_outShape = { randomVec3(_rng, 2.0f), randomDir(_rng), randomIn(_rng, 0.1f, 2.0f) };
}

static void randomShape(bx::RngMwc& _rng, bx::Triangle& _outShape)
{
	const bx::Vec3 center = randomVec3(_rng, 2.0f);
	_outShape =
	{
		bx::add(center, randomVec3(_rng, 1.5f) ),
		bx::add(center, randomVec3(_rng, 1.5f) ),
		bx::add(center, randomVec3(_rng, 1.5f) ),
	};
}

static void randomShape(bx::RngMwc& _rng, bx::Plane& _outShape)
{
	_outShape.normal = randomDir(_rng);
	_outShape.dist   = randomIn(_rng, -3.0f, 3.0f);
}

template<typename Ty>
static void randomShape(bx::RngMwc& _rng, Ty& _outShape)
{
	const bx::Vec3 pos = randomVec3(_rng, 2.0f);
	_outShape = { pos, bx::mad(randomDir(_rng), randomIn(_rng, 0.2f, 3.0f), pos), randomIn(_rng, 0.1f, 1.3f) };
}

template<typename Ty>
static Ty makeShape()
{
	if constexpr (bx::isSame<Ty, bx::Plane>() )
	{
		return Ty(bx::InitNone);
	}
	else
	{
		return Ty();
	}
}

template<typename TyA, typename TyB>
static void testOverlap(bx::RngMwc& _rng)
{
	uint32_t numOverlaps = 0;
	uint32_t numApart    = 0;

	for (uint32_t ii = 0; ii < 400; ++ii)
	{
		TyA shapeA = makeShape<TyA>();
		TyB shapeB = makeShape<TyB>();
		randomShape(_rng, shapeA);
		randomShape(_rng, shapeB);

		bx::Vec3 pos  = { 0.0f, 0.0f, 0.0f };
		float    dist = 0.0f;
		float    half = 0.0f;

		for (uint32_t jj = 0; jj < 200; ++jj)
		{
			const bx::Vec3 pa = nearest(shapeA, pos);
			pos  = nearest(shapeB, pa);
			dist = bx::distance(pa, pos);
			half = 99 == jj ? dist : half;
		}

		if (dist < 1.0e-6f)
		{
			++numOverlaps;
			INFO("overlap " << ii);
			CHECK(bx::overlap(shapeA, shapeB) );
			CHECK(bx::overlap(shapeB, shapeA) );
		}
		else if (dist > 0.02f
		     &&  half - dist < 1.0e-5f)
		{
			++numApart;
			INFO("apart " << ii << ", " << dist);
			CHECK(!bx::overlap(shapeA, shapeB) );
			CHECK(!bx::overlap(shapeB, shapeA) );
		}
	}

	REQUIRE(10 < numOverlaps);
	REQUIRE(10 < numApart);
}

template<typename TyA, typename... TyB>
static void testOverlaps(bx::RngMwc& _rng)
{
	(testOverlap<TyA, TyB>(_rng), ...);
}

TEST_CASE("overlap agrees with distance", "[bounds]")
{
	bx::RngMwc rng;
	testOverlaps<bx::Aabb,     bx::Sphere, bx::Aabb, bx::Plane, bx::Triangle, bx::Cylinder, bx::Capsule, bx::Cone, bx::Disk, bx::Obb>(rng);
	testOverlaps<bx::Obb,      bx::Sphere,           bx::Plane, bx::Triangle, bx::Cylinder, bx::Capsule, bx::Cone, bx::Disk, bx::Obb>(rng);
	testOverlaps<bx::Capsule,  bx::Sphere,           bx::Plane, bx::Triangle, bx::Cylinder, bx::Capsule, bx::Cone, bx::Disk>(rng);
	testOverlaps<bx::Cylinder, bx::Sphere,           bx::Plane, bx::Triangle, bx::Cylinder,              bx::Cone, bx::Disk>(rng);
	testOverlaps<bx::Cone,     bx::Sphere,           bx::Plane, bx::Triangle,                            bx::Cone, bx::Disk>(rng);
	testOverlaps<bx::Disk,     bx::Sphere,           bx::Plane, bx::Triangle,                                      bx::Disk>(rng);
	testOverlaps<bx::Triangle, bx::Sphere,           bx::Plane, bx::Triangle>(rng);
	testOverlaps<bx::Sphere,   bx::Sphere,           bx::Plane>(rng);
}

TEST_CASE("closestPoint agrees with nearest", "[bounds]")
{
	bx::RngMwc rng;

	for (uint32_t ii = 0; ii < 1000; ++ii)
	{
		const bx::Vec3 pos = randomVec3(rng, 5.0f);

		bx::Triangle triangle;
		randomShape(rng, triangle);
		CHECK(bx::isEqual(bx::distance(pos, bx::closestPoint(triangle, pos) ), bx::distance(pos, nearest(triangle, pos) ), 0.001f) );

		bx::Obb obb;
		randomShape(rng, obb);
		CHECK(bx::isEqual(bx::closestPoint(obb, pos), nearest(obb, pos), 0.001f) );
	}
}

static void testHit(const bx::Hit& _hit, const bx::Vec3& _pos, const bx::Vec3& _normal, float _dist)
{
	REQUIRE(bx::isEqual(_hit.pos, _pos, 0.0001f) );
	REQUIRE(bx::isEqual(_hit.plane.normal, _normal, 0.0001f) );
	REQUIRE(bx::isEqual(_hit.plane.dist, _dist, 0.0001f) );
}

TEST_CASE("toAabb axis aligned bx::Cylinder, and bx::Disk", "[bounds]")
{
	bx::Aabb aabb;

	bx::toAabb(aabb, makeCylinder({1.0f, 2.0f, 3.0f}, 2.0f, 0.5f) );
	REQUIRE(bx::isEqual(aabb.min, {0.5f, 0.0f, 2.5f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, {1.5f, 4.0f, 3.5f}, 0.0001f) );

	bx::toAabb(aabb, bx::Disk{ {1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 1.0f}, 0.5f });
	REQUIRE(bx::isEqual(aabb.min, {0.5f, 1.5f, 3.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(aabb.max, {1.5f, 2.5f, 3.0f}, 0.0001f) );
}

TEST_CASE("bx::Aabb holds its own corners", "[bounds]")
{
	bx::RngMwc rng;

	for (uint32_t ii = 0; ii < 1000; ++ii)
	{
		const bx::Vec3 a = { bx::frndh(&rng), bx::frndh(&rng), bx::frndh(&rng) };
		const bx::Vec3 b = { bx::frndh(&rng), bx::frndh(&rng), bx::frndh(&rng) };

		bx::Aabb aabb = { a, a };
		bx::aabbExpand(aabb, b);

		REQUIRE(bx::overlap(aabb, a) );
		REQUIRE(bx::overlap(aabb, b) );
		REQUIRE(bx::overlap(aabb, aabb.min) );
		REQUIRE(bx::overlap(aabb, aabb.max) );
	}
}

TEST_CASE("overlap bx::Interval", "[bounds]")
{
	REQUIRE( bx::overlap(bx::Interval(1.0f), 1.0f) );
	REQUIRE( bx::overlap(bx::Interval(0.0f, 1.0f), bx::Interval(1.0f, 2.0f) ) );
	REQUIRE(!bx::overlap(bx::Interval(0.0f, 1.0f), bx::Interval(1.1f, 2.0f) ) );
}

TEST_CASE("intersect bx::Ray along axis", "[bounds]")
{
	const bx::Ray down = { {0.25f, 5.0f, 0.0f}, {0.0f, -2.0f, 0.0f} };
	const bx::Ray up   = { {0.25f, -5.0f, 0.0f}, {0.0f, 1.0f, 0.0f} };
	const bx::Ray past = { {1.25f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f} };

	bx::Hit hit;

	const bx::Cylinder cylinder = makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	REQUIRE(bx::intersect(down, cylinder, &hit) );
	testHit(hit, {0.25f, 2.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 1.5f);
	REQUIRE(bx::intersect(up, cylinder, &hit) );
	testHit(hit, {0.25f, -2.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 3.0f);
	REQUIRE(!bx::intersect(past, cylinder) );

	const bx::Capsule capsule = makeCapsule({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const float       top     = bx::sqrt(1.0f - 0.25f*0.25f);
	REQUIRE(bx::intersect(down, capsule, &hit) );
	testHit(hit, {0.25f, 2.0f + top, 0.0f}, {0.25f, top, 0.0f}, (3.0f - top)*0.5f);
	REQUIRE(bx::intersect(up, capsule, &hit) );
	testHit(hit, {0.25f, -2.0f - top, 0.0f}, {0.25f, -top, 0.0f}, 3.0f - top);
	REQUIRE(!bx::intersect(past, capsule) );

	const bx::Cone cone = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);
	const bx::Vec3 side = bx::normalize(bx::Vec3{2.0f, 1.0f, 0.0f});
	REQUIRE(bx::intersect(down, cone, &hit) );
	testHit(hit, {0.25f, 1.5f, 0.0f}, side, 1.75f);
	REQUIRE(bx::intersect(up, cone, &hit) );
	testHit(hit, {0.25f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 5.0f);
	REQUIRE(!bx::intersect(past, cone) );

	REQUIRE(bx::intersect(bx::Ray{ {0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f} }, cone, &hit) );
	testHit(hit, {0.0f, 2.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, 3.0f);
}

TEST_CASE("intersect bx::Ray starts next to bx::Cylinder cap", "[bounds]")
{
	const bx::Ray ray = { {0.5f, 3.0f, 0.0f}, bx::normalize(bx::Vec3{-0.1f, -1.0f, 0.0f}) };

	bx::Hit hit;
	REQUIRE(bx::intersect(ray, makeCylinder({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f), &hit) );
	REQUIRE(bx::isEqual(hit.pos, {0.4f, 2.0f, 0.0f}, 0.0001f) );
	REQUIRE(bx::isEqual(hit.plane.normal, {0.0f, 1.0f, 0.0f}, 0.0001f) );
	REQUIRE(bx::intersect(ray, makeCapsule({0.0f, 0.0f, 0.0f}, 1.0f, 1.0f) ) );
}

TEST_CASE("intersect bx::Ray hits only what is in front", "[bounds]")
{
	const bx::Triangle triangle = { {-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, -1.0f, 0.0f} };
	const bx::Disk     disk     = { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, 1.0f };
	const bx::Plane    plane    = { {0.0f, 0.0f, -1.0f}, 0.0f };
	const bx::Cone     cone     = makeCone({0.0f, 0.0f, 0.0f}, 2.0f, 1.0f);

	const bx::Ray behind = { {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f} };
	REQUIRE(!bx::intersect(behind, triangle) );
	REQUIRE(!bx::intersect(behind, disk) );
	REQUIRE(!bx::intersect(behind, plane) );
	REQUIRE(!bx::intersect(behind, plane, true) );

	for (float zz : { 0.0f, -1.0f, 1.0f })
	{
		const bx::Ray along = { {-5.0f, 0.0f, zz}, {1.0f, 0.0f, 0.0f} };
		REQUIRE(!bx::intersect(along, triangle) );
		REQUIRE(!bx::intersect(along, disk) );
		REQUIRE(!bx::intersect(along, plane) );
		REQUIRE(!bx::intersect(along, plane, true) );
	}

	const bx::Ray back = { {0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f} };
	bx::Hit hit;
	REQUIRE(!bx::intersect(back, plane) );
	REQUIRE( bx::intersect(back, plane, true, &hit) );
	REQUIRE(bx::isEqual(hit.plane.dist, 5.0f, 0.0001f) );

	REQUIRE(!bx::intersect(bx::Ray{ {-5.0f, 3.0f, 0.0f}, {1.0f, 0.0f, 0.0f} }, cone) );
	REQUIRE(!bx::intersect(bx::Ray{ { 0.0f, 0.5f, 0.0f}, {1.0f, 0.0f, 0.0f} }, cone) );

	REQUIRE(bx::intersect(bx::Ray{ {-2.0f, 4.0f, 0.0f}, bx::normalize(bx::Vec3{2.2f, -3.0f, 0.0f}) }, cone, &hit) );
	REQUIRE(2.0f > hit.pos.y);
}

TEST_CASE("intersect bx::Ray/box on edge, and flat box", "[bounds]")
{
	bx::Aabb aabb;
	bx::toAabb(aabb, bx::Vec3{1.0f, 1.0f, 1.0f});
	const bx::Obb obb = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f});

	const bx::Ray edge = { {-3.0f, -3.0f, 0.0f}, {1.0f, 1.0f, 0.0f} };
	bx::Hit hit;
	REQUIRE(bx::intersect(edge, aabb, &hit) );
	REQUIRE(bx::isEqual(bx::length(hit.plane.normal), 1.0f, 0.0001f) );
	REQUIRE(bx::intersect(edge, obb, &hit) );
	REQUIRE(bx::isEqual(bx::length(hit.plane.normal), 1.0f, 0.0001f) );

	const bx::Ray down = { {0.5f, 5.0f, 0.5f}, {0.0f, -1.0f, 0.0f} };
	bx::toAabb(aabb, bx::Vec3{1.0f, 0.0f, 1.0f});
	REQUIRE(bx::intersect(down, aabb, &hit) );
	testHit(hit, {0.5f, 0.0f, 0.5f}, {0.0f, 1.0f, 0.0f}, 5.0f);
	REQUIRE(bx::intersect(down, makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f}), &hit) );
	testHit(hit, {0.5f, 0.0f, 0.5f}, {0.0f, 1.0f, 0.0f}, 5.0f);
}

TEST_CASE("intersect bx::Ray from far away", "[bounds]")
{
	const bx::Ray ray = { {-5000.0f, 0.05f, 0.0f}, {1.0f, 0.0f, 0.0f} };
	const float   xx  = -bx::sqrt(0.1f*0.1f - 0.05f*0.05f);

	bx::Hit hit;
	REQUIRE(bx::intersect(ray, bx::Sphere{ {0.0f, 0.0f, 0.0f}, 0.1f }, &hit) );
	REQUIRE(bx::isEqual(hit.pos, {xx, 0.05f, 0.0f}, 0.0001f) );
	REQUIRE(bx::intersect(ray, makeCapsule({0.0f, 0.0f, 0.0f}, 1.0f, 0.1f, {0.0f, 0.0f, 1.0f}), &hit) );
	REQUIRE(bx::isEqual(hit.pos, {xx, 0.05f, 0.0f}, 0.0001f) );
	REQUIRE(bx::intersect(ray, makeCylinder({0.0f, 0.0f, 0.0f}, 1.0f, 0.1f, {0.0f, 0.0f, 1.0f}), &hit) );
	REQUIRE(bx::isEqual(hit.pos, {xx, 0.05f, 0.0f}, 0.0001f) );
}

TEST_CASE("calcMinBoundingSphere is the smallest", "[bounds]")
{
	const bx::Vec3 cube[] =
	{
		{-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
		{-1.0f,  1.0f, -1.0f}, { 1.0f,  1.0f, -1.0f},
		{-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
		{-1.0f,  1.0f,  1.0f}, { 1.0f,  1.0f,  1.0f},
	};

	bx::Sphere sphere;
	bx::calcMinBoundingSphere(sphere, cube, BX_COUNTOF(cube), sizeof(bx::Vec3) );
	REQUIRE(sphere.radius <= 1.74f);

	const bx::Vec3 triangle[] = { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.5f, 0.8660254f, 0.0f} };
	bx::calcMinBoundingSphere(sphere, triangle, BX_COUNTOF(triangle), sizeof(bx::Vec3) );
	REQUIRE(sphere.radius >= 0.5773f);
	REQUIRE(sphere.radius <= 0.5773f*1.01f);

	bx::calcMinBoundingSphere(sphere, &cube[7], 1, sizeof(bx::Vec3) );
	REQUIRE(bx::isEqual(sphere.center, {1.0f, 1.0f, 1.0f}, 0.0001f) );
	REQUIRE(0.0f == sphere.radius);
}

TEST_CASE("buildFrustumPlanes order", "[bounds]")
{
	const bx::Vec3 pos[] =
	{
		{   0.0f,   0.0f,   5.0f },
		{   0.0f,   0.0f, 200.0f },
		{   0.0f,   0.0f,   0.5f },
		{  20.0f,   0.0f,   5.0f },
		{ -20.0f,   0.0f,   5.0f },
		{   0.0f, -20.0f,   5.0f },
		{   0.0f,  20.0f,   5.0f },
	};

	for (bool homogeneousNdc : { false, true })
	{
		float proj[16];
		bx::mtxProj(proj, 60.0f, 1.0f, 1.0f, 100.0f, homogeneousNdc);

		bx::Plane planes[6] = { bx::InitNone, bx::InitNone, bx::InitNone, bx::InitNone, bx::InitNone, bx::InitNone };
		bx::buildFrustumPlanes(planes, proj, homogeneousNdc);

		for (uint32_t ii = 0; ii < BX_COUNTOF(pos); ++ii)
		{
			for (uint32_t jj = 0; jj < BX_COUNTOF(planes); ++jj)
			{
				REQUIRE( (0.0f <= bx::distance(planes[jj], pos[ii]) ) == (ii != jj + 1) );
			}
		}
	}
}

TEST_CASE("overlap flat shapes in the same plane", "[bounds]")
{
	const bx::Triangle triangle = { {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}, {0.0f, 2.0f, 0.0f} };
	const bx::Triangle inside   = { {0.2f, 0.2f, 0.0f}, {0.4f, 0.2f, 0.0f}, {0.2f, 0.4f, 0.0f} };
	const bx::Triangle outside  = { {1.2f, 1.2f, 0.0f}, {2.0f, 1.2f, 0.0f}, {1.2f, 2.0f, 0.0f} };
	const bx::Triangle above    = { {0.2f, 0.2f, 0.1f}, {0.4f, 0.2f, 0.1f}, {0.2f, 0.4f, 0.1f} };
	REQUIRE( bx::overlap(triangle, triangle) );
	REQUIRE( bx::overlap(triangle, inside) );
	REQUIRE( bx::overlap(inside, triangle) );
	REQUIRE(!bx::overlap(triangle, outside) );
	REQUIRE(!bx::overlap(triangle, above) );

	const bx::Vec3 up = {0.0f, 0.0f, 1.0f};
	REQUIRE( bx::overlap(triangle, bx::Disk{ {0.5f, 0.5f, 0.0f}, up, 0.1f }) );
	REQUIRE( bx::overlap(triangle, bx::Disk{ {1.5f, 1.5f, 0.0f}, up, 0.8f }) );
	REQUIRE(!bx::overlap(triangle, bx::Disk{ {1.5f, 1.5f, 0.0f}, up, 0.6f }) );
	REQUIRE(!bx::overlap(triangle, bx::Disk{ {0.5f, 0.5f, 0.1f}, up, 0.1f }) );

	const bx::Disk disk = { {0.0f, 0.0f, 0.0f}, up, 1.0f };
	REQUIRE( bx::overlap(disk, disk) );
	REQUIRE( bx::overlap(disk, bx::Disk{ {1.4f, 0.0f, 0.0f}, bx::neg(up), 0.5f }) );
	REQUIRE(!bx::overlap(disk, bx::Disk{ {1.6f, 0.0f, 0.0f}, up, 0.5f }) );
	REQUIRE(!bx::overlap(disk, bx::Disk{ {0.0f, 0.0f, 0.1f}, up, 0.5f }) );

	const bx::Obb flat  = makeObb({0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f});
	const bx::Obb line  = makeObb({0.0f, 0.0f, 0.0f}, {3.0f, 0.0f, 0.0f});
	const bx::Obb point = makeObb({0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 0.0f});
	REQUIRE( bx::overlap(flat, flat) );
	REQUIRE( bx::overlap(flat, line) );
	REQUIRE( bx::overlap(flat, point) );
	REQUIRE(!bx::overlap(line, point) );
	REQUIRE( bx::overlap(flat, triangle) );
	REQUIRE(!bx::overlap(flat, above) );
	REQUIRE( bx::overlap(line, makeCylinder({2.0f, 0.5f, 0.0f}, 1.0f, 0.1f) ) );
	REQUIRE(!bx::overlap(line, makeCylinder({2.0f, 1.5f, 0.0f}, 1.0f, 0.1f) ) );
}

TEST_CASE("overlap bx::Triangle/bx::Capsule through, and next to", "[bounds]")
{
	const bx::Triangle triangle = { {-2.0f, 0.0f, -2.0f}, {2.0f, 0.0f, -2.0f}, {0.0f, 0.0f, 2.0f} };
	REQUIRE( bx::overlap(triangle, makeCapsule({0.0f, 0.5f, 0.0f}, 5.0f, 0.01f) ) );
	REQUIRE( bx::overlap(triangle, makeCapsule({0.0f, 1.2f, 0.0f}, 1.0f, 0.3f) ) );
	REQUIRE(!bx::overlap(triangle, makeCapsule({0.0f, 1.4f, 0.0f}, 1.0f, 0.3f) ) );
	REQUIRE( bx::overlap(triangle, makeCapsule({0.0f, 0.0f, 2.2f}, 1.0f, 0.3f) ) );
	REQUIRE(!bx::overlap(triangle, makeCapsule({0.0f, 0.0f, 2.4f}, 1.0f, 0.3f) ) );
	REQUIRE( bx::overlap(triangle, makeCapsule({0.0f, 0.2f, 0.0f}, 5.0f, 0.3f, {1.0f, 0.0f, 0.0f}) ) );
}
