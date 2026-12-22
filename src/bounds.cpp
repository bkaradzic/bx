/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx#license-bsd-2-clause
 */

#include <bx/math.h>
#include <bx/bounds.h>

namespace bx
{
	Vec3 getCenter(const Aabb& _aabb)
	{
		return mul(add(_aabb.min, _aabb.max), 0.5f);
	}

	Vec3 getExtents(const Aabb& _aabb)
	{
		return mul(sub(_aabb.max, _aabb.min), 0.5f);
	}

	Vec3 getCenter(const Triangle& _triangle)
	{
		return mul(add(add(_triangle.v0, _triangle.v1), _triangle.v2), 1.0f/3.0f);
	}

	void toAabb(Aabb& _outAabb, const Vec3& _extents)
	{
		_outAabb.min = neg(_extents);
		_outAabb.max =     _extents;
	}

	void toAabb(Aabb& _outAabb, const Vec3& _center, const Vec3& _extents)
	{
		_outAabb.min = sub(_center, _extents);
		_outAabb.max = add(_center, _extents);
	}

	static Vec3 calcDiskExtents(const Vec3& _normal, float _radius)
	{
		// Reference(s):
		// - https://web.archive.org/web/20181113055756/http://iquilezles.org/www/articles/diskbbox/diskbbox.htm
		//
		const Vec3 nsq = mul(_normal, _normal);

		return
		{
			_radius * sqrt(nsq.y + nsq.z),
			_radius * sqrt(nsq.z + nsq.x),
			_radius * sqrt(nsq.x + nsq.y),
		};
	}

	void toAabb(Aabb& _outAabb, const Cylinder& _cylinder)
	{
		const Vec3 axis   = normalize(sub(_cylinder.end, _cylinder.pos) );
		const Vec3 extent = calcDiskExtents(axis, _cylinder.radius);

		_outAabb.min = sub(min(_cylinder.pos, _cylinder.end), extent);
		_outAabb.max = add(max(_cylinder.pos, _cylinder.end), extent);
	}

	void toAabb(Aabb& _outAabb, const Disk& _disk)
	{
		const Vec3 extent = calcDiskExtents(_disk.normal, _disk.radius);

		_outAabb.min = sub(_disk.center, extent);
		_outAabb.max = add(_disk.center, extent);
	}

	void toAabb(Aabb& _outAabb, const Obb& _obb)
	{
		Vec3 xyz = { 1.0f, 1.0f, 1.0f };
		Vec3 tmp = mul(xyz, _obb.mtx);

		_outAabb.min = tmp;
		_outAabb.max = tmp;

		for (uint32_t ii = 1; ii < 8; ++ii)
		{
			xyz.x = ii & 1 ? -1.0f : 1.0f;
			xyz.y = ii & 2 ? -1.0f : 1.0f;
			xyz.z = ii & 4 ? -1.0f : 1.0f;
			tmp = mul(xyz, _obb.mtx);

			_outAabb.min = min(_outAabb.min, tmp);
			_outAabb.max = max(_outAabb.max, tmp);
		}
	}

	void toAabb(Aabb& _outAabb, const Sphere& _sphere)
	{
		const float radius = _sphere.radius;
		_outAabb.min = sub(_sphere.center, radius);
		_outAabb.max = add(_sphere.center, radius);
	}

	void toAabb(Aabb& _outAabb, const Triangle& _triangle)
	{
		_outAabb.min = min(_triangle.v0, _triangle.v1, _triangle.v2);
		_outAabb.max = max(_triangle.v0, _triangle.v1, _triangle.v2);
	}

	void aabbTransformToObb(Obb& _obb, const Aabb& _aabb, const float* _mtx)
	{
		toObb(_obb, _aabb);
		float result[16];
		mtxMul(result, _obb.mtx, _mtx);
		memCopy(_obb.mtx, result, sizeof(result) );
	}

	void toAabb(Aabb& _outAabb, const void* _vertices, uint32_t _numVertices, uint32_t _stride)
	{
		Vec3 mn(InitNone);
		Vec3 mx(InitNone);
		uint8_t* vertex = (uint8_t*)_vertices;

		mn = mx = load<Vec3>(vertex);
		vertex += _stride;

		for (uint32_t ii = 1; ii < _numVertices; ++ii)
		{
			const Vec3 pos = load<Vec3>(vertex);
			vertex += _stride;

			mn = min(pos, mn);
			mx = max(pos, mx);
		}

		_outAabb.min = mn;
		_outAabb.max = mx;
	}

	void toAabb(Aabb& _outAabb, const float* _mtx, const void* _vertices, uint32_t _numVertices, uint32_t _stride)
	{
		Vec3 mn(InitNone);
		Vec3 mx(InitNone);
		uint8_t* vertex = (uint8_t*)_vertices;
		mn = mx = mul(load<Vec3>(vertex), _mtx);

		vertex += _stride;

		for (uint32_t ii = 1; ii < _numVertices; ++ii)
		{
			Vec3 pos = mul(load<Vec3>(vertex), _mtx);
			vertex += _stride;

			mn = min(pos, mn);
			mx = max(pos, mx);
		}

		_outAabb.min = mn;
		_outAabb.max = mx;
	}

	float calcAreaAabb(const Aabb& _aabb)
	{
		const float ww = _aabb.max.x - _aabb.min.x;
		const float hh = _aabb.max.y - _aabb.min.y;
		const float dd = _aabb.max.z - _aabb.min.z;
		return 2.0f * (ww*hh + ww*dd + hh*dd);
	}

	void aabbExpand(Aabb& _outAabb, float _factor)
	{
		_outAabb.min.x -= _factor;
		_outAabb.min.y -= _factor;
		_outAabb.min.z -= _factor;
		_outAabb.max.x += _factor;
		_outAabb.max.y += _factor;
		_outAabb.max.z += _factor;
	}

	void aabbExpand(Aabb& _outAabb, const Vec3& _pos)
	{
		_outAabb.min = min(_outAabb.min, _pos);
		_outAabb.max = max(_outAabb.max, _pos);
	}

	void toObb(Obb& _outObb, const Aabb& _aabb)
	{
		memSet(_outObb.mtx, 0, sizeof(_outObb.mtx) );
		_outObb.mtx[ 0] = (_aabb.max.x - _aabb.min.x) * 0.5f;
		_outObb.mtx[ 5] = (_aabb.max.y - _aabb.min.y) * 0.5f;
		_outObb.mtx[10] = (_aabb.max.z - _aabb.min.z) * 0.5f;
		_outObb.mtx[12] = (_aabb.min.x + _aabb.max.x) * 0.5f;
		_outObb.mtx[13] = (_aabb.min.y + _aabb.max.y) * 0.5f;
		_outObb.mtx[14] = (_aabb.min.z + _aabb.max.z) * 0.5f;
		_outObb.mtx[15] = 1.0f;
	}

	void calcObb(Obb& _outObb, const void* _vertices, uint32_t _numVertices, uint32_t _stride, uint32_t _steps)
	{
		Aabb aabb;
		toAabb(aabb, _vertices, _numVertices, _stride);
		float minArea = calcAreaAabb(aabb);

		Obb best;
		toObb(best, aabb);

		float angleStep = float(kPiHalf/_steps);
		float ax = 0.0f;
		float mtx[16];

		for (uint32_t ii = 0; ii < _steps; ++ii)
		{
			float ay = 0.0f;

			for (uint32_t jj = 0; jj < _steps; ++jj)
			{
				float az = 0.0f;

				for (uint32_t kk = 0; kk < _steps; ++kk)
				{
					mtxRotateXYZ(mtx, ax, ay, az);

					float mtxT[16];
					mtxTranspose(mtxT, mtx);
					toAabb(aabb, mtxT, _vertices, _numVertices, _stride);

					float area = calcAreaAabb(aabb);
					if (area < minArea)
					{
						minArea = area;
						aabbTransformToObb(best, aabb, mtx);
					}

					az += angleStep;
				}

				ay += angleStep;
			}

			ax += angleStep;
		}

		memCopy(&_outObb, &best, sizeof(Obb) );
	}

	void calcMaxBoundingSphere(Sphere& _sphere, const void* _vertices, uint32_t _numVertices, uint32_t _stride)
	{
		Aabb aabb;
		toAabb(aabb, _vertices, _numVertices, _stride);

		Vec3 center = getCenter(aabb);

		float maxDistSq = 0.0f;
		uint8_t* vertex = (uint8_t*)_vertices;

		for (uint32_t ii = 0; ii < _numVertices; ++ii)
		{
			const Vec3& pos = load<Vec3>(vertex);
			vertex += _stride;

			const Vec3 tmp = sub(pos, center);
			const float distSq = dot(tmp, tmp);
			maxDistSq = max(distSq, maxDistSq);
		}

		_sphere.center = center;
		_sphere.radius = sqrt(maxDistSq);
	}

	void calcMinBoundingSphere(Sphere& _sphere, const void* _vertices, uint32_t _numVertices, uint32_t _stride, float _step)
	{
		// Reference(s):
		//
		// - Smaller Core-Sets for Balls, Mihai Badoiu, Kenneth L. Clarkson

		Aabb aabb;
		toAabb(aabb, _vertices, _numVertices, _stride);

		Vec3  center   = getCenter(aabb);
		Vec3  best     = center;
		float bestSq   = kFloatInfinity;

		const uint32_t numSteps = uint32_t(ceil(1.0f/clamp(_step, 1.0e-6f, 1.0f) ) );

		for (uint32_t ii = 0; ii <= numSteps; ++ii)
		{
			const uint8_t* vertex = (const uint8_t*)_vertices;

			Vec3  farthest  = center;
			float maxDistSq = 0.0f;

			for (uint32_t jj = 0; jj < _numVertices; ++jj, vertex += _stride)
			{
				const Vec3  pos    = load<Vec3>(vertex);
				const float distSq = distanceSq(pos, center);

				if (distSq > maxDistSq)
				{
					maxDistSq = distSq;
					farthest  = pos;
				}
			}

			if (maxDistSq < bestSq)
			{
				bestSq = maxDistSq;
				best   = center;
			}

			center = lerp(center, farthest, 1.0f/float(ii + 2) );
		}

		_sphere.center = best;
		_sphere.radius = sqrt(bestSq);
	}

	void buildFrustumPlanes(Plane* _result, const float* _viewProj, bool _homogeneousNdc)
	{
		const float xw = _viewProj[ 3];
		const float yw = _viewProj[ 7];
		const float zw = _viewProj[11];
		const float ww = _viewProj[15];

		const float xz = _viewProj[ 2];
		const float yz = _viewProj[ 6];
		const float zz = _viewProj[10];
		const float wz = _viewProj[14];

		Plane& near   = _result[0];
		Plane& far    = _result[1];
		Plane& left   = _result[2];
		Plane& right  = _result[3];
		Plane& top    = _result[4];
		Plane& bottom = _result[5];

		near.normal.x = xw - xz;
		near.normal.y = yw - yz;
		near.normal.z = zw - zz;
		near.dist     = ww - wz;

		far.normal.x = xw + xz;
		far.normal.y = yw + yz;
		far.normal.z = zw + zz;
		far.dist     = ww + wz;

		if (!_homogeneousNdc)
		{
			far.normal.x = xz;
			far.normal.y = yz;
			far.normal.z = zz;
			far.dist     = wz;
		}

		const float xx = _viewProj[ 0];
		const float yx = _viewProj[ 4];
		const float zx = _viewProj[ 8];
		const float wx = _viewProj[12];

		left.normal.x = xw - xx;
		left.normal.y = yw - yx;
		left.normal.z = zw - zx;
		left.dist     = ww - wx;

		right.normal.x = xw + xx;
		right.normal.y = yw + yx;
		right.normal.z = zw + zx;
		right.dist     = ww + wx;

		const float xy = _viewProj[ 1];
		const float yy = _viewProj[ 5];
		const float zy = _viewProj[ 9];
		const float wy = _viewProj[13];

		top.normal.x = xw + xy;
		top.normal.y = yw + yy;
		top.normal.z = zw + zy;
		top.dist     = ww + wy;

		bottom.normal.x = xw - xy;
		bottom.normal.y = yw - yy;
		bottom.normal.z = zw - zy;
		bottom.dist     = ww - wy;

		for (uint32_t ii = 0; ii < 6; ++ii)
		{
			Plane& plane = _result[ii];

			const float invLen = divSafe(1.0f, length(plane.normal) );
			plane.normal = mul(plane.normal, invLen);
			plane.dist  *= invLen;
		}
	}

	Ray makeRay(float _x, float _y, const float* _invVp)
	{
		Ray ray;

		const Vec3 near = { _x, _y, 0.0f };
		ray.pos = mulH(near, _invVp);

		const Vec3 far = { _x, _y, 1.0f };
		Vec3 tmp = mulH(far, _invVp);

		const Vec3 dir = sub(tmp, ray.pos);
		ray.dir = normalize(dir);

		return ray;
	}

	bool intersect(const Ray& _ray, const Aabb& _aabb, Hit* _hit)
	{
		const Vec3 invDir = rcpSafe(_ray.dir);
		const Vec3 tmp0   = sub(_aabb.min, _ray.pos);
		const Vec3 t0     = mul(tmp0, invDir);
		const Vec3 tmp1   = sub(_aabb.max, _ray.pos);
		const Vec3 t1     = mul(tmp1, invDir);

		const Vec3 mn = min(t0, t1);
		const Vec3 mx = max(t0, t1);

		const float tmin = max(mn.x, mn.y, mn.z);
		const float tmax = min(mx.x, mx.y, mx.z);

		if (0.0f > tmax
		||  tmin > tmax)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = mn.x == tmin
				? Vec3{ -sign(_ray.dir.x), 0.0f, 0.0f }
				: mn.y == tmin
				? Vec3{ 0.0f, -sign(_ray.dir.y), 0.0f }
				: Vec3{ 0.0f, 0.0f, -sign(_ray.dir.z) }
				;
			_hit->plane.dist = tmin;
			_hit->pos        = getPointAt(_ray, tmin);
		}

		return true;
	}

	static Vec3 getRow(const Obb& _obb, uint32_t _row)
	{
		const float* row = &_obb.mtx[_row*4];
		return { row[0], row[1], row[2] };
	}

	bool intersect(const Ray& _ray, const Obb& _obb, Hit* _hit)
	{
		Vec3 axis[3] = { getRow(_obb, 0), getRow(_obb, 1), getRow(_obb, 2) };
		const Vec3 toCenter = sub(getRow(_obb, 3), _ray.pos);

		float    tmin  = -kFloatInfinity;
		float    tmax  =  kFloatInfinity;
		uint32_t enter = 0;

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const float lenSq = dot(axis[ii], axis[ii]);

			if (kFloatSmallest >= lenSq)
			{
				axis[ii] = cross(axis[(ii + 1)%3], axis[(ii + 2)%3]);

				if (kFloatSmallest >= dot(axis[ii], axis[ii]) )
				{
					return false;
				}
			}

			const float invDir = rcpSafe(dot(axis[ii], _ray.dir) );
			const float center = dot(axis[ii], toCenter);
			const float t0     = (center - lenSq)*invDir;
			const float t1     = (center + lenSq)*invDir;
			const float tnear  = min(t0, t1);

			if (tnear > tmin)
			{
				tmin  = tnear;
				enter = ii;
			}

			tmax = min(tmax, max(t0, t1) );
		}

		if (0.0f > tmax
		||  tmin > tmax)
		{
			return false;
		}

		if (NULL != _hit)
		{
			const Vec3 normal = normalize(axis[enter]);

			_hit->plane.normal = 0.0f < dot(normal, _ray.dir) ? neg(normal) : normal;
			_hit->plane.dist   = tmin;
			_hit->pos          = getPointAt(_ray, tmin);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Disk& _disk, Hit* _hit)
	{
		Plane plane(_disk.normal, -dot(_disk.center, _disk.normal) );

		Hit tmpHit;
		_hit = NULL != _hit ? _hit : &tmpHit;

		if (intersect(_ray, plane, _hit) )
		{
			const Vec3 tmp = sub(_disk.center, _hit->pos);
			return dot(tmp, tmp) <= square(_disk.radius);
		}

		return false;
	}

	static float closestTo(const Ray& _ray, const Vec3& _pos)
	{
		return dot(sub(_pos, _ray.pos), _ray.dir)*rcpSafe(dot(_ray.dir, _ray.dir) );
	}

	struct AxisRay
	{
		AxisRay(const Vec3& _pos, const Vec3& _dir, const Vec3& _axis)
			: posAlong(dot(_pos, _axis) )
			, dirAlong(dot(_dir, _axis) )
			, posRadial(nms(_axis, posAlong, _pos) )
			, dirRadial(nms(_axis, dirAlong, _dir) )
		{
		}

		bool intersect(float& _outEnter, float& _outLeave, float _radius) const
		{
			const float invLenSq = rcpSafe(dot(dirRadial, dirRadial) );
			const float tc       = -dot(posRadial, dirRadial)*invLenSq;
			const Vec3  closest  = mad(dirRadial, tc, posRadial);
			const float inside   = square(_radius) - dot(closest, closest);

			if (0.0f > inside)
			{
				return false;
			}

			const float half = sqrt(inside*invLenSq);
			_outEnter = tc - half;
			_outLeave = tc + half;
			return true;
		}

		Vec3 radialAt(float _t) const
		{
			return mad(dirRadial, _t, posRadial);
		}

		float posAlong;
		float dirAlong;
		Vec3  posRadial;
		Vec3  dirRadial;
	};

	bool intersect(const Ray& _ray, const Cylinder& _cylinder, Hit* _hit)
	{
		const Vec3  axis = sub(_cylinder.end, _cylinder.pos);
		const float len  = length(axis);
		const Vec3  up   = normalize(axis);

		const float tc  = closestTo(_ray, getPointAt(LineSegment{_cylinder.pos, _cylinder.end}, 0.5f) );
		const Vec3  pos = getPointAt(_ray, tc);

		const AxisRay ray(sub(pos, _cylinder.pos), _ray.dir, up);

		float enter, leave;

		if (!ray.intersect(enter, leave, _cylinder.radius) )
		{
			return false;
		}

		const float invAlong = rcpSafe(ray.dirAlong);
		const float t0       = (0.0f - ray.posAlong)*invAlong;
		const float t1       = (len  - ray.posAlong)*invAlong;
		const float enterCap = min(t0, t1);
		const float tt       = max(enter, enterCap);

		if (tt > min(leave, max(t0, t1) )
		||  0.0f > tc + tt)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = enter >= enterCap
				? normalize(ray.radialAt(enter) )
				: mul(up, -sign(ray.dirAlong) )
				;
			_hit->plane.dist = tc + tt;
			_hit->pos        = mad(_ray.dir, tt, pos);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Capsule& _capsule, Hit* _hit)
	{
		const Vec3  axis = sub(_capsule.end, _capsule.pos);
		const float len  = length(axis);

		const float tc  = closestTo(_ray, getPointAt(LineSegment{_capsule.pos, _capsule.end}, 0.5f) );
		const Vec3  pos = getPointAt(_ray, tc);

		const AxisRay ray(sub(pos, _capsule.pos), _ray.dir, normalize(axis) );

		float enter, leave;

		if (!ray.intersect(enter, leave, _capsule.radius) )
		{
			return false;
		}

		const float along = ray.posAlong + ray.dirAlong*enter;

		if (0.0f > along
		||  len  < along)
		{
			return intersect(_ray, Sphere{0.0f > along ? _capsule.pos : _capsule.end, _capsule.radius}, _hit);
		}

		if (0.0f > tc + enter)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = normalize(ray.radialAt(enter) );
			_hit->plane.dist   = tc + enter;
			_hit->pos          = mad(_ray.dir, enter, pos);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Cone& _cone, Hit* _hit)
	{
		const Vec3  axis  = sub(_cone.pos, _cone.end);
		const float len   = length(axis);
		const Vec3  down  = normalize(axis);
		const float slope = _cone.radius*rcpSafe(len);

		const float tc  = closestTo(_ray, getPointAt(LineSegment{_cone.pos, _cone.end}, 0.5f) );
		const Vec3  pos = getPointAt(_ray, tc);

		const AxisRay ray(sub(pos, _cone.end), _ray.dir, down);

		float tt = 0.0f;
		Vec3  normal = down;

		const float tb     = (len - ray.posAlong)*rcpSafe(ray.dirAlong);
		const Vec3  onBase = ray.radialAt(tb);

		if (0.0f > ray.dirAlong
		&&  dot(onBase, onBase) <= square(_cone.radius) )
		{
			tt = tb;
		}
		else
		{
			const float posSlope = ray.posAlong*slope;
			const float dirSlope = ray.dirAlong*slope;

			const float aa = dot(ray.dirRadial, ray.dirRadial) - square(dirSlope);
			const float bb = dot(ray.posRadial, ray.dirRadial) - posSlope*dirSlope;
			const float cc = dot(ray.posRadial, ray.posRadial) - square(posSlope);

			const float det = square(bb) - aa*cc;

			if (-1.0e-6f*square(bb) > det)
			{
				return false;
			}

			const float detSqrt = sqrt(max(det, 0.0f) );
			tt = 0.0f < bb
				? (-bb - detSqrt)*rcpSafe(aa)
				: cc*rcpSafe(detSqrt - bb)
				;

			const float along = ray.posAlong + ray.dirAlong*tt;
			const float slack = len*1.0e-5f;

			if (-slack      > along
			||  len + slack < along)
			{
				return false;
			}

			const Vec3  radial    = ray.radialAt(tt);
			const float radialLen = length(radial);
			const float invLen    = (len + _cone.radius)*1.0e-5f < radialLen ? 1.0f/radialLen : 0.0f;
			normal = normalize(nms(down, slope, mul(radial, invLen) ) );
		}

		if (0.0f > tc + tt)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = normal;
			_hit->plane.dist   = tc + tt;
			_hit->pos          = mad(_ray.dir, tt, pos);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Plane& _plane, bool _doublesided, Hit* _hit)
	{
		const float dist  = distance(_plane, _ray.pos);
		const float ndotd = dot(_ray.dir, _plane.normal);

		if (0.0f == ndotd
		|| (!_doublesided && (0.0f > dist || 0.0f < ndotd) ) )
		{
			return false;
		}

		const float tt = -dist/ndotd;

		if (0.0f > tt)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = _plane.normal;
			_hit->plane.dist = tt;
			_hit->pos = getPointAt(_ray, tt);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Sphere& _sphere, Hit* _hit)
	{
		const float tc      = closestTo(_ray, _sphere.center);
		const Vec3  closest = sub(getPointAt(_ray, tc), _sphere.center);
		const float inside  = square(_sphere.radius) - dot(closest, closest);

		if (0.0f >= inside)
		{
			return false;
		}

		const float half = sqrt(inside*rcpSafe(dot(_ray.dir, _ray.dir) ) );
		const float tt   = tc - half;

		if (0.0f >= tt)
		{
			return false;
		}

		if (NULL != _hit)
		{
			const Vec3 point = mad(_ray.dir, -half, closest);

			_hit->plane.normal = normalize(point);
			_hit->plane.dist   = tt;
			_hit->pos          = add(_sphere.center, point);
		}

		return true;
	}

	bool intersect(const Ray& _ray, const Triangle& _triangle, Hit* _hit)
	{
		const Vec3 edge10 = sub(_triangle.v1, _triangle.v0);
		const Vec3 edge02 = sub(_triangle.v0, _triangle.v2);
		const Vec3 normal = cross(edge02, edge10);
		const Vec3 vo     = sub(_triangle.v0, _ray.pos);
		const Vec3 dxo    = cross(_ray.dir, vo);
		const float det = dot(normal, _ray.dir);

		if (0.0f <= det)
		{
			return false;
		}

		const float invDet = 1.0f/det;
		const float tt     = dot(normal, vo) * invDet;

		if (0.0f > tt)
		{
			return false;
		}

		const float bz = dot(dxo, edge02) * invDet;
		const float by = dot(dxo, edge10) * invDet;
		const float bx = 1.0f - by - bz;

		if (0.0f > bx
		||  0.0f > by
		||  0.0f > bz)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->plane.normal = normalize(normal);

			_hit->plane.dist = tt;
			_hit->pos  = getPointAt(_ray, tt);
		}

		return true;
	}

	Vec3 barycentric(const Triangle& _triangle, const Vec3& _pos)
	{
		const Vec3 v0 = sub(_triangle.v1, _triangle.v0);
		const Vec3 v1 = sub(_triangle.v2, _triangle.v0);
		const Vec3 v2 = sub(_pos, _triangle.v0);

		const float dot00 = dot(v0, v0);
		const float dot01 = dot(v0, v1);
		const float dot02 = dot(v0, v2);
		const float dot11 = dot(v1, v1);
		const float dot12 = dot(v1, v2);

		const float invDenom = 1.0f/(dot00*dot11 - square(dot01) );

		const float vv = (dot11*dot02 - dot01*dot12)*invDenom;
		const float ww = (dot00*dot12 - dot01*dot02)*invDenom;
		const float uu = 1.0f - vv - ww;

		return { uu, vv, ww };
	}

	void calcPlane(Plane& _outPlane, const Disk& _disk)
	{
		calcPlane(_outPlane, _disk.normal, _disk.center);
	}

	void calcPlane(Plane& _outPlane, const Triangle& _triangle)
	{
		calcPlane(_outPlane, _triangle.v0, _triangle.v1, _triangle.v2);
	}

	float projectToAxis(const Vec3& _axis, const Vec3& _point)
	{
		return dot(_axis, _point);
	}

	Vec3 intersectPlanes(const Plane& _pa, const Plane& _pb, const Plane& _pc)
	{
		const Vec3 axb  = cross(_pa.normal, _pb.normal);
		const Vec3 bxc  = cross(_pb.normal, _pc.normal);
		const Vec3 cxa  = cross(_pc.normal, _pa.normal);
		const Vec3 tmp0 = mul(bxc, _pa.dist);
		const Vec3 tmp1 = mul(cxa, _pb.dist);
		const Vec3 tmp2 = mul(axb, _pc.dist);
		const Vec3 tmp3 = add(tmp0, tmp1);
		const Vec3 tmp4 = add(tmp3, tmp2);

		const float denom = dot(_pa.normal, bxc);
		const Vec3 result = mul(tmp4, -1.0f/denom);

		return result;
	}

	bool intersect(float& _outTa, float& _outTb, const LineSegment& _a, const LineSegment& _b)
	{
		// Reference(s):
		//
		// - The shortest line between two lines in 3D
		//   https://web.archive.org/web/20120309093234/http://paulbourke.net/geometry/lineline3d/

		const Vec3 bd = sub(_b.end, _b.pos);
		if (isNearZero(bd) )
		{
			return false;
		}

		const Vec3 ad = sub(_a.end, _a.pos);
		if (isNearZero(ad) )
		{
			return false;
		}

		const Vec3  ab = sub(_a.pos, _b.pos);

		const float d0 = projectToAxis(ab, bd);
		const float d1 = projectToAxis(ad, bd);
		const float d2 = projectToAxis(ab, ad);
		const float d3 = projectToAxis(bd, bd);
		const float d4 = projectToAxis(ad, ad);

		const float denom = d4*d3 - square(d1);

		float ta = 0.0f;

		if (!isNearZero(denom) )
		{
			ta = (d0*d1 - d2*d3)/denom;
		}

		_outTa = ta;
		_outTb = (d0+d1*ta)/d3;

		return true;
	}

	bool intersect(const LineSegment& _a, const LineSegment& _b)
	{
		float ta, tb;
		if (!intersect(ta, tb, _a, _b) )
		{
			return false;
		}

		return 0.0f <= ta
			&& 1.0f >= ta
			&& 0.0f <= tb
			&& 1.0f >= tb
			;
	}

	bool intersect(const LineSegment& _line, const Plane& _plane, Hit* _hit)
	{
		const float dist  = distance(_plane, _line.pos);
		const float flip  = sign(dist);
		const Vec3  dir   = normalize(sub(_line.end, _line.pos) );
		const float ndotd = dot(dir, _plane.normal);
		const float tt    = -dist/ndotd;
		const float len   = length(sub(_line.end, _line.pos) );

		if (tt < 0.0f || tt > len)
		{
			return false;
		}

		if (NULL != _hit)
		{
			_hit->pos = mad(dir, tt, _line.pos);

			_hit->plane.normal =  mul(_plane.normal, flip);
			_hit->plane.dist   = -dot(_hit->plane.normal, _hit->pos);
		}

		return true;
	}

	float distance(const Plane& _plane, const LineSegment& _line)
	{
		const float pd = distance(_plane, _line.pos);
		const float ed = distance(_plane, _line.end);
		return 0.0f >= pd*ed ? 0.0f : min(abs(pd), abs(ed) );
	}

	Vec3 closestPoint(const Line& _line, const Vec3& _point)
	{
		const float tt = projectToAxis(_line.dir, sub(_point, _line.pos) );
		return getPointAt(_line, tt);
	}

	Vec3 closestPoint(const LineSegment& _line, const Vec3& _point, float& _outT)
	{
		const Vec3  axis     = sub(_line.end, _line.pos);
		const float lengthSq = dot(axis, axis);
		const float tt       = clamp(divSafe(projectToAxis(axis, sub(_point, _line.pos) ), lengthSq), 0.0f, 1.0f);
		_outT = tt;
		return mad(axis, tt, _line.pos);
	}

	Vec3 closestPoint(const LineSegment& _line, const Vec3& _point)
	{
		float ignored;
		return closestPoint(_line, _point, ignored);
	}

	void closestPoint(const LineSegment& _a, const LineSegment& _b, float& _outS, float& _outT)
	{
		const Vec3  d1 = sub(_a.end, _a.pos);
		const Vec3  d2 = sub(_b.end, _b.pos);
		const Vec3  r  = sub(_a.pos, _b.pos);

		const float a = dot(d1, d1);
		const float e = dot(d2, d2);
		const float f = dot(d2, r);

		if (a <= kFloatSmallest && e <= kFloatSmallest)
		{
			_outS = _outT = 0.0f;
			return;
		}

		if (a <= kFloatSmallest)
		{
			_outS = 0.0f;
			_outT = clamp(divSafe(f, e), 0.0f, 1.0f);
			return;
		}

		const float c = dot(d1, r);
		if (e <= kFloatSmallest)
		{
			_outT = 0.0f;
			_outS = clamp(divSafe(-c, a), 0.0f, 1.0f);
			return;
		}

		const float b     = dot(d1, d2);
		const float denom = a * e - b * b;

		_outS = (denom > kFloatSmallest)
			? clamp(divSafe(b * f - c * e, denom), 0.0f, 1.0f)
			: 0.0f
			;

		_outT = divSafe(b * _outS + f, e);

		if (_outT < 0.0f)
		{
			_outT = 0.0f;
			_outS = clamp(divSafe(-c, a), 0.0f, 1.0f);
		}
		else if (_outT > 1.0f)
		{
			_outT = 1.0f;
			_outS = clamp(divSafe(b - c, a), 0.0f, 1.0f);
		}
	}

	static float distanceSq(const LineSegment& _a, const LineSegment& _b)
	{
		float ta, tb;
		closestPoint(_a, _b, ta, tb);
		return distanceSq(getPointAt(_a, ta), getPointAt(_b, tb) );
	}

	Vec3 closestPoint(const Plane& _plane, const Vec3& _point)
	{
		const float dist = distance(_plane, _point);
		return sub(_point, mul(_plane.normal, dist) );
	}

	Vec3 closestPoint(const Aabb& _aabb, const Vec3& _point)
	{
		return clamp(_point, _aabb.min, _aabb.max);
	}

	Vec3 closestPoint(const Obb& _obb, const Vec3& _point)
	{
		const Vec3 center = getRow(_obb, 3);
		const Vec3 dir    = sub(_point, center);

		Vec3 result = center;

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const Vec3 axis = getRow(_obb, ii);
			result = mad(axis, clamp(divSafe(dot(dir, axis), dot(axis, axis) ), -1.0f, 1.0f), result);
		}

		return result;
	}

	Vec3 closestPoint(const Vec3& _center, const Vec3& _halfExtents, const Quaternion& _rotation, const Vec3& _point)
	{
		const Vec3 local = mul(sub(_point, _center), conjugate(_rotation) );
		const Vec3 clamped = {
			clamp(local.x, -_halfExtents.x, _halfExtents.x),
			clamp(local.y, -_halfExtents.y, _halfExtents.y),
			clamp(local.z, -_halfExtents.z, _halfExtents.z),
		};
		return add(_center, mul(clamped, _rotation) );
	}

	static Vec3 closestPoint(const Vec3& _v0, const Vec3& _v1, const Vec3& _v2, const Vec3& _point, uint32_t& _outMask)
	{
		// Reference(s):
		//
		// - Real-Time Collision Detection, Christer Ericson, 5.1.5 Closest Point on Triangle to Point

		const Vec3 e01 = sub(_v1, _v0);
		const Vec3 e02 = sub(_v2, _v0);

		const Vec3  p0 = sub(_point, _v0);
		const float d1 = dot(e01, p0);
		const float d2 = dot(e02, p0);

		if (0.0f >= d1
		&&  0.0f >= d2)
		{
			_outMask = 1;
			return _v0;
		}

		const Vec3  p1 = sub(_point, _v1);
		const float d3 = dot(e01, p1);
		const float d4 = dot(e02, p1);

		if (0.0f <= d3
		&&  d4   <= d3)
		{
			_outMask = 2;
			return _v1;
		}

		const Vec3  p2 = sub(_point, _v2);
		const float d5 = dot(e01, p2);
		const float d6 = dot(e02, p2);

		if (0.0f <= d6
		&&  d5   <= d6)
		{
			_outMask = 4;
			return _v2;
		}

		const float w2 = d1*d4 - d3*d2;

		if (0.0f >= w2
		&&  0.0f <= d1
		&&  0.0f >= d3
		&&  d1   >  d3)
		{
			_outMask = 1|2;
			return mad(e01, divSafe(d1, d1 - d3), _v0);
		}

		const float w1 = d5*d2 - d1*d6;

		if (0.0f >= w1
		&&  0.0f <= d2
		&&  0.0f >= d6
		&&  d2   >  d6)
		{
			_outMask = 1|4;
			return mad(e02, divSafe(d2, d2 - d6), _v0);
		}

		const float w0  = d3*d6 - d5*d4;
		const float d43 = d4 - d3;
		const float d56 = d5 - d6;

		if (0.0f >= w0
		&&  0.0f <= d43
		&&  0.0f <= d56
		&&  0.0f <  d43 + d56)
		{
			_outMask = 2|4;
			return mad(sub(_v2, _v1), divSafe(d43, d43 + d56), _v1);
		}

		const Vec3  normal = cross(e01, e02);
		const float lenSq  = dot(normal, normal);

		if (lenSq > 1.0e-12f*dot(e01, e01)*dot(e02, e02) )
		{
			_outMask = 1|2|4;
			return nms(normal, dot(normal, p0)/lenSq, _point);
		}

		const LineSegment edge[] = { { _v0, _v1 }, { _v0, _v2 }, { _v1, _v2 } };
		const uint32_t    mask[] = { 1|2, 1|4, 2|4 };

		Vec3  result  = _v0;
		float closest = kFloatInfinity;

		for (uint32_t ii = 0; ii < BX_COUNTOF(edge); ++ii)
		{
			const Vec3  pos    = closestPoint(edge[ii], _point);
			const float distSq = distanceSq(pos, _point);

			if (distSq < closest)
			{
				closest  = distSq;
				result   = pos;
				_outMask = mask[ii];
			}
		}

		return result;
	}

	Vec3 closestPoint(const Triangle& _triangle, const Vec3& _point)
	{
		uint32_t ignored;
		return closestPoint(_triangle.v0, _triangle.v1, _triangle.v2, _point, ignored);
	}

	static Vec3 support(const Capsule& _capsule, const Vec3& _dir)
	{
		return dot(_dir, _capsule.pos) >= dot(_dir, _capsule.end) ? _capsule.pos : _capsule.end;
	}

	static Vec3 support(const Aabb& _aabb, const Vec3& _dir)
	{
		return
		{
			0.0f > _dir.x ? _aabb.min.x : _aabb.max.x,
			0.0f > _dir.y ? _aabb.min.y : _aabb.max.y,
			0.0f > _dir.z ? _aabb.min.z : _aabb.max.z,
		};
	}

	static Vec3 support(const Triangle& _triangle, const Vec3& _dir)
	{
		const float d0 = dot(_dir, _triangle.v0);
		const float d1 = dot(_dir, _triangle.v1);
		const float d2 = dot(_dir, _triangle.v2);

		if (d0 >= d1)
		{
			return d0 >= d2 ? _triangle.v0 : _triangle.v2;
		}

		return d1 >= d2 ? _triangle.v1 : _triangle.v2;
	}

	struct Round
	{
		Vec3  pos    = InitNone;
		Vec3  end    = InitNone;
		Vec3  axis   = InitNone;
		float radius;
		float endRadius;
	};

	static Vec3 support(const Round& _round, const Vec3& _dir)
	{
		const float dirSq  = dot(_dir, _dir);
		Vec3        radial = nms(_round.axis, dot(_dir, _round.axis), _dir);
		float       lenSq  = dot(radial, radial);

		if (lenSq < 1.0e-2f*dirSq)
		{
			radial = nms(_round.axis, dot(radial, _round.axis), radial);
			lenSq  = dot(radial, radial);
		}

		const float invLen = lenSq <= 1.0e-12f*dirSq ? 0.0f : rsqrt(lenSq);

		const Vec3 pos = mad(radial, _round.radius   *invLen, _round.pos);
		const Vec3 end = mad(radial, _round.endRadius*invLen, _round.end);

		return dot(_dir, pos) >= dot(_dir, end) ? pos : end;
	}

	template<typename Ty>
	static const Ty& toConvex(const Ty& _shape)
	{
		return _shape;
	}

	static Round toConvex(const Disk& _disk)
	{
		return { _disk.center, _disk.center, _disk.normal, _disk.radius, _disk.radius };
	}

	static Round toConvex(const Cylinder& _cylinder)
	{
		return { _cylinder.pos, _cylinder.end, normalize(sub(_cylinder.end, _cylinder.pos) ), _cylinder.radius, _cylinder.radius };
	}

	static Round toConvex(const Cone& _cone)
	{
		return { _cone.pos, _cone.end, normalize(sub(_cone.end, _cone.pos) ), _cone.radius, 0.0f };
	}

	template<typename Ty>
	static float getMargin(const Ty& /*_shape*/)
	{
		return 0.0f;
	}

	static float getMargin(const Capsule& _capsule)
	{
		return _capsule.radius;
	}

	struct Simplex
	{
		bool reduce(Vec3& _outClosest)
		{
			uint32_t mask = 0;

			switch (num)
			{
			case 1:
				_outClosest = vertex[0];
				return true;

			case 2:
				{
					float tt;
					_outClosest = closestPoint(LineSegment{vertex[0], vertex[1]}, Vec3(0.0f), tt);
					mask = 0.0f >= tt ? 1 : 1.0f <= tt ? 2 : 1|2;
				}
				break;

			case 3:
				_outClosest = closestPoint(vertex[0], vertex[1], vertex[2], Vec3(0.0f), mask);
				break;

			default:
				{
					static constexpr uint8_t kFace[3][4] =
					{
						{ 0, 1, 3, 2 },
						{ 0, 2, 3, 1 },
						{ 1, 2, 3, 0 },
					};

					float closestSq = kFloatInfinity;

					for (uint32_t ii = 0; ii < BX_COUNTOF(kFace); ++ii)
					{
						const uint8_t* face = kFace[ii];
						const Vec3& v0 = vertex[face[0] ];
						const Vec3& v1 = vertex[face[1] ];
						const Vec3& v2 = vertex[face[2] ];

						const Vec3  normal   = cross(sub(v1, v0), sub(v2, v0) );
						const float origin   = -dot(normal, v0);
						const float opposite =  dot(normal, sub(vertex[face[3] ], v0) );

						if (0.0f < origin*opposite)
						{
							continue;
						}

						uint32_t faceMask;
						const Vec3  pos    = closestPoint(v0, v1, v2, Vec3(0.0f), faceMask);
						const float distSq = dot(pos, pos);

						if (distSq < closestSq)
						{
							closestSq   = distSq;
							_outClosest = pos;
							mask = 0
								| (0 != (faceMask & 1) ? 1<<face[0] : 0)
								| (0 != (faceMask & 2) ? 1<<face[1] : 0)
								| (0 != (faceMask & 4) ? 1<<face[2] : 0)
								;
						}
					}

					if (0 == mask)
					{
						return false;
					}
				}
				break;
			}

			uint32_t count = 0;

			for (uint32_t ii = 0; ii < num; ++ii)
			{
				if (0 != (mask & (1<<ii) ) )
				{
					vertex[count++] = vertex[ii];
				}
			}

			num = count;

			if (2 == num)
			{
				const Vec3 axis = sub(vertex[1], vertex[0]);
				_outClosest = nms(axis, divSafe(dot(_outClosest, axis), dot(axis, axis) ), _outClosest);
			}

			return true;
		}

		Vec3 vertex[4] = { InitNone, InitNone, InitNone, InitNone };
		uint32_t num   = 0;
	};

	template<typename TyA, typename TyB>
	static bool overlapConvexImpl(const TyA& _a, const TyB& _b, const Vec3& _closest)
	{
		// Reference(s):
		//
		// - A Fast and Robust GJK Implementation for Collision Detection of Convex Objects,
		//   Gino van den Bergen

		const float marginSq = square(getMargin(_a) + getMargin(_b) );

		Vec3  closest   = _closest;
		float closestSq = dot(closest, closest);
		float maxSq     = closestSq;

		Simplex simplex;

		for (uint32_t ii = 0; ii < 64; ++ii)
		{
			if (closestSq <= max(marginSq, 1.0e-12f*maxSq) )
			{
				return true;
			}

			const Vec3  vertex = sub(support(_a, neg(closest) ), support(_b, closest) );
			const float along  = dot(closest, vertex);

			if (0.0f < along
			&&  square(along) > marginSq*closestSq)
			{
				return false;
			}

			if (closestSq - along <= 1.0e-6f*closestSq)
			{
				return false;
			}

			maxSq = max(maxSq, dot(vertex, vertex) );

			simplex.vertex[simplex.num++] = vertex;

			if (!simplex.reduce(closest) )
			{
				return true;
			}

			const float distSq = dot(closest, closest);

			if (0 != ii
			&&  distSq >= closestSq)
			{
				return closestSq <= 1.0e-9f*maxSq;
			}

			closestSq = distSq;
		}

		return false;
	}

	template<typename TyA, typename TyB>
	static bool overlapConvex(const TyA& _a, const TyB& _b, const Vec3& _posA, const Vec3& _posB)
	{
		return overlapConvexImpl(toConvex(_a), toConvex(_b), sub(_posA, _posB) );
	}

	static LineSegment getAxis(const Capsule& _capsule)
	{
		return { _capsule.pos, _capsule.end };
	}

	static LineSegment getAxis(const Cylinder& _cylinder)
	{
		return { _cylinder.pos, _cylinder.end };
	}

	static LineSegment getAxis(const Cone& _cone)
	{
		return { _cone.pos, _cone.end };
	}

	static Vec3 closestPoint(const Capsule& _capsule, const Vec3& _pos)
	{
		const Vec3  pos  = closestPoint(getAxis(_capsule), _pos);
		const Vec3  dir  = sub(_pos, pos);
		const float dist = length(dir);

		return dist <= _capsule.radius ? _pos : mad(dir, _capsule.radius/dist, pos);
	}

	static Vec3 closestPoint(const Disk& _disk, const Vec3& _pos)
	{
		const Vec3  dir    = sub(_pos, _disk.center);
		const Vec3  radial = nms(_disk.normal, dot(dir, _disk.normal), dir);
		const float dist   = length(radial);

		return mad(radial, dist <= _disk.radius ? 1.0f : _disk.radius/dist, _disk.center);
	}

	static Vec3 closestPoint(const Cylinder& _cylinder, const Vec3& _pos)
	{
		const Vec3  axis   = sub(_cylinder.end, _cylinder.pos);
		const Vec3  dir    = sub(_pos, _cylinder.pos);
		const float tt     = divSafe(dot(axis, dir), dot(axis, axis) );
		const Vec3  radial = nms(axis, tt, dir);
		const float dist   = length(radial);
		const Vec3  pos    = mad(axis, clamp(tt, 0.0f, 1.0f), _cylinder.pos);

		return mad(radial, dist <= _cylinder.radius ? 1.0f : _cylinder.radius/dist, pos);
	}

	static Vec3 closestPoint(const Cone& _cone, const Vec3& _pos)
	{
		const Vec3  axis   = sub(_cone.end, _cone.pos);
		const Vec3  dir    = sub(_pos, _cone.pos);
		const float lenSq  = dot(axis, axis);
		const float tt     = divSafe(dot(axis, dir), lenSq);
		const Vec3  radial = nms(axis, tt, dir);
		const float dist   = length(radial);

		const float side   = divSafe(tt*lenSq - (dist - _cone.radius)*_cone.radius, lenSq + square(_cone.radius) );
		const float ts     = clamp(min(max(tt, 0.0f), side), 0.0f, 1.0f);
		const float radius = _cone.radius*(1.0f - ts);

		return mad(radial, dist <= radius ? 1.0f : radius/dist, mad(axis, ts, _cone.pos) );
	}

	static Vec3 getInside(const Aabb& _aabb)
	{
		return getCenter(_aabb);
	}

	static Vec3 getInside(const Capsule& _capsule)
	{
		return getPointAt(getAxis(_capsule), 0.5f);
	}

	static Vec3 getInside(const Cylinder& _cylinder)
	{
		return getPointAt(getAxis(_cylinder), 0.5f);
	}

	static Vec3 getInside(const Cone& _cone)
	{
		return getPointAt(getAxis(_cone), 0.25f);
	}

	template<typename Ty>
	static bool isApart(const Triangle& _triangle, const Ty& _shape)
	{
		const Vec3  e01    = sub(_triangle.v1, _triangle.v0);
		const Vec3  e02    = sub(_triangle.v2, _triangle.v0);
		const Vec3  normal = cross(e01, e02);
		const float lenSq  = dot(normal, normal);

		if (lenSq <= 1.0e-8f*dot(e01, e01)*dot(e02, e02) )
		{
			return false;
		}

		Plane plane(InitNone);
		calcPlane(plane, mul(normal, rsqrt(lenSq) ), _triangle.v0);

		return !overlap(plane, _shape);
	}

	template<typename TyA, typename TyB>
	static bool findCommonPoint(const TyA& _a, const TyB& _b, const Vec3& _start)
	{
		const Vec3 inside = getInside(_b);

		Vec3 pos = _start;

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			pos = closestPoint(_a, pos);

			if (overlap(_b, pos) )
			{
				return true;
			}

			pos = lerp(closestPoint(_b, pos), inside, 0.1f);
		}

		return false;
	}

	static bool isApart(const LineSegment& _a, const LineSegment& _b, const Vec3& _posA, const Vec3& _posB, float _radius)
	{
		return distanceSq(_posA, _posB) >
			  square(_radius)*1.01f
			+ (distanceSq(_a.pos, _a.end) + distanceSq(_b.pos, _b.end) )*1.0e-4f
			;
	}

	static void closestPoints(const LineSegment& _a, const LineSegment& _b, Vec3& _outA, Vec3& _outB)
	{
		const Vec3  da = sub(_a.end, _a.pos);
		const Vec3  db = sub(_b.end, _b.pos);
		const float aa = dot(da, da);
		const float bb = dot(db, db);
		const float ab = dot(da, db);

		float ta, tb;

		if (aa*bb - square(ab) > 1.0e-6f*aa*bb)
		{
			closestPoint(_a, _b, ta, tb);
			_outA = getPointAt(_a, ta);
			_outB = getPointAt(_b, tb);
			return;
		}

		const float invLenSq = divSafe(1.0f, aa);
		const float t0 = clamp(dot(sub(_b.pos, _a.pos), da)*invLenSq, 0.0f, 1.0f);
		const float t1 = clamp(dot(sub(_b.end, _a.pos), da)*invLenSq, 0.0f, 1.0f);

		_outB = closestPoint(_b, getPointAt(_a, 0.5f*(t0 + t1) ) );
		_outA = closestPoint(_a, _outB);
	}

	template<typename TyA, typename TyB>
	static bool overlapAround(const TyA& _a, const TyB& _b)
	{
		Vec3 posA(InitNone);
		Vec3 posB(InitNone);
		closestPoints(getAxis(_a), getAxis(_b), posA, posB);

		if (isApart(getAxis(_a), getAxis(_b), posA, posB, _a.radius + _b.radius) )
		{
			return false;
		}

		const Vec3 pos = lerp(posA, posB, divSafe(_a.radius, _a.radius + _b.radius) );

		return findCommonPoint(_a, _b, pos)
			|| overlapConvex(_a, _b, posA, posB)
			;
	}

	static void closestPoints(const LineSegment& _line, const Aabb& _aabb, Vec3& _outLine, Vec3& _outAabb)
	{
		const Vec3 axis = sub(_line.end, _line.pos);

		const auto derivative = [&](float _tt)
		{
			const Vec3 pos = mad(axis, _tt, _line.pos);
			return dot(axis, sub(pos, closestPoint(_aabb, pos) ) );
		};

		float ta = 0.0f;
		float tb = 1.0f;
		float da = derivative(ta);
		float db = derivative(tb);
		float tt = 0.0f <= da ? 0.0f : 1.0f;

		if (0.0f > da
		&&  0.0f < db)
		{
			const Vec3 invAxis  = rcpSafe(axis);
			const Vec3 crossMin = mul(sub(_aabb.min, _line.pos), invAxis);
			const Vec3 crossMax = mul(sub(_aabb.max, _line.pos), invAxis);

			const float crossing[] = { crossMin.x, crossMax.x, crossMin.y, crossMax.y, crossMin.z, crossMax.z };

			for (const float tc : crossing)
			{
				if (ta < tc
				&&  tb > tc)
				{
					const float dd = derivative(tc);

					if (0.0f > dd)
					{
						ta = tc;
						da = dd;
					}
					else
					{
						tb = tc;
						db = dd;
					}
				}
			}

			tt = lerp(ta, tb, da/(da - db) );
		}

		_outLine = mad(axis, tt, _line.pos);
		_outAabb = closestPoint(_aabb, _outLine);
	}

	template<typename Ty>
	static bool overlapAround(const Aabb& _aabb, const Ty& _shape)
	{
		Vec3 pos(InitNone);
		Vec3 posAabb(InitNone);
		closestPoints(getAxis(_shape), _aabb, pos, posAabb);

		if (isApart(getAxis(_shape), LineSegment{pos, pos}, posAabb, pos, _shape.radius) )
		{
			return false;
		}

		return findCommonPoint(_aabb, _shape, posAabb)
			|| overlapConvex(_aabb, _shape, posAabb, pos)
			;
	}

	struct LocalBox
	{
		LocalBox(const Obb& _obb)
			: center(getRow(_obb, 3) )
			, xx(getRow(_obb, 0) )
			, yy(getRow(_obb, 1) )
			, zz(getRow(_obb, 2) )
		{
			Vec3 extents = { length(xx), length(yy), length(zz) };

			if (kNearZero >= min(extents.x, extents.y, extents.z) )
			{
				completeAxes(extents);
			}
			else
			{
				const Vec3 invLen = rcp(extents);
				xx = mul(xx, invLen.x);
				yy = mul(yy, invLen.y);
				zz = mul(zz, invLen.z);
			}

			aabb = { neg(extents), extents };
		}

		BX_NO_INLINE void completeAxes(Vec3& _extents)
		{
			Vec3*  axis[]   = { &xx, &yy, &zz };
			float* extent[] = { &_extents.x, &_extents.y, &_extents.z };

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				if (kNearZero < *extent[ii])
				{
					*axis[ii] = mul(*axis[ii], 1.0f/ *extent[ii]);
				}
				else
				{
					*axis[ii]   = Vec3(0.0f);
					*extent[ii] = 0.0f;
				}
			}

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				if (0.0f != *extent[ii])
				{
					continue;
				}

				const Vec3 next = *axis[(ii + 1)%3];
				const Vec3 prev = *axis[(ii + 2)%3];
				const Vec3 side = cross(next, prev);

				if (0.5f < dot(side, side) )
				{
					*axis[ii] = side;
					continue;
				}

				const Vec3 other = 0.5f < dot(next, next) ? next : prev;

				if (0.5f < dot(other, other) )
				{
					Vec3 ignored(InitNone);
					calcTangentFrame(*axis[ii], ignored, other);
				}
				else
				{
					*axis[ii] = { 1.0f, 0.0f, 0.0f };
				}
			}
		}

		Vec3 dir(const Vec3& _dir) const
		{
			return { dot(_dir, xx), dot(_dir, yy), dot(_dir, zz) };
		}

		Vec3 pos(const Vec3& _pos) const
		{
			return dir(sub(_pos, center) );
		}

		Disk to(const Disk& _disk) const
		{
			return { pos(_disk.center), dir(_disk.normal), _disk.radius };
		}

		Triangle to(const Triangle& _triangle) const
		{
			return { pos(_triangle.v0), pos(_triangle.v1), pos(_triangle.v2) };
		}

		static void setRow(Obb& _outObb, uint32_t _row, const Vec3& _value)
		{
			float* row = &_outObb.mtx[_row*4];
			row[0] = _value.x;
			row[1] = _value.y;
			row[2] = _value.z;
			row[3] = 3 == _row ? 1.0f : 0.0f;
		}

		Obb to(const Obb& _obb) const
		{
			Obb result;
			setRow(result, 0, dir(getRow(_obb, 0) ) );
			setRow(result, 1, dir(getRow(_obb, 1) ) );
			setRow(result, 2, dir(getRow(_obb, 2) ) );
			setRow(result, 3, pos(getRow(_obb, 3) ) );
			return result;
		}

		template<typename Ty>
		Ty to(const Ty& _shape) const
		{
			return { pos(_shape.pos), pos(_shape.end), _shape.radius };
		}

		Vec3 center = InitNone;
		Vec3 xx     = InitNone;
		Vec3 yy     = InitNone;
		Vec3 zz     = InitNone;
		Aabb aabb;
	};

	template<typename Ty>
	static bool overlapBox(const Obb& _obb, const Ty& _shape)
	{
		const LocalBox box(_obb);
		return overlap(box.aabb, box.to(_shape) );
	}

	bool overlap(const Aabb& _aabb, const Vec3& _pos)
	{
		return _pos.x >= _aabb.min.x
			&& _pos.y >= _aabb.min.y
			&& _pos.z >= _aabb.min.z
			&& _pos.x <= _aabb.max.x
			&& _pos.y <= _aabb.max.y
			&& _pos.z <= _aabb.max.z
			;
	}

	bool overlap(const Aabb& _aabbA, const Aabb& _aabbB)
	{
		return true
			&& overlap(Interval{_aabbA.min.x, _aabbA.max.x}, Interval{_aabbB.min.x, _aabbB.max.x})
			&& overlap(Interval{_aabbA.min.y, _aabbA.max.y}, Interval{_aabbB.min.y, _aabbB.max.y})
			&& overlap(Interval{_aabbA.min.z, _aabbA.max.z}, Interval{_aabbB.min.z, _aabbB.max.z})
			;
	}

	bool overlap(const Aabb& _aabb, const Plane& _plane)
	{
		const Vec3 center = getCenter(_aabb);
		const float dist  = distance(_plane, center);

		const Vec3 extents = getExtents(_aabb);
		const Vec3 normal  = abs(_plane.normal);
		const float radius = dot(extents, normal);

		return abs(dist) <= radius;
	}

	bool overlap(const Aabb& _aabb, const Triangle& _triangle)
	{
		// Reference(s):
		//
		// - Real-Time Collision Detection, Christer Ericson, 5.2.9 Testing AABB Against Triangle

		const Vec3 center  = getCenter(_aabb);
		const Vec3 extents = getExtents(_aabb);

		const Vec3 v0 = sub(_triangle.v0, center);
		const Vec3 v1 = sub(_triangle.v1, center);
		const Vec3 v2 = sub(_triangle.v2, center);

		const Vec3 vmin = min(v0, v1, v2);
		const Vec3 vmax = max(v0, v1, v2);

		if (vmin.x >  extents.x
		||  vmin.y >  extents.y
		||  vmin.z >  extents.z
		||  vmax.x < -extents.x
		||  vmax.y < -extents.y
		||  vmax.z < -extents.z)
		{
			return false;
		}

		const Vec3 edge[] = { sub(v1, v0), sub(v2, v1), sub(v0, v2) };

		const Vec3  normal = cross(edge[0], edge[1]);
		const float radius = dot(abs(normal), extents);
		const float d0     = dot(normal, v0);
		const float d1     = dot(normal, v1);
		const float d2     = dot(normal, v2);

		if (min(d0, d1, d2) >  radius
		||  max(d0, d1, d2) < -radius)
		{
			return false;
		}

		const Vec3 on[]  = { v0, v1, v2 };
		const Vec3 off[] = { v2, v0, v1 };

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const Vec3 ee = edge[ii];
			const Vec3 ae = abs(ee);
			const Vec3 pa = on[ii];
			const Vec3 pb = off[ii];

			const float xa = pa.z*ee.y - pa.y*ee.z;
			const float xb = pb.z*ee.y - pb.y*ee.z;
			const float ya = pa.x*ee.z - pa.z*ee.x;
			const float yb = pb.x*ee.z - pb.z*ee.x;
			const float za = pa.y*ee.x - pa.x*ee.y;
			const float zb = pb.y*ee.x - pb.x*ee.y;

			const float rx = extents.y*ae.z + extents.z*ae.y;
			const float ry = extents.x*ae.z + extents.z*ae.x;
			const float rz = extents.x*ae.y + extents.y*ae.x;

			if (max(min(xa, xb), -max(xa, xb) ) > rx
			||  max(min(ya, yb), -max(ya, yb) ) > ry
			||  max(min(za, zb), -max(za, zb) ) > rz)
			{
				return false;
			}
		}

		return true;
	}

	bool overlap(const Aabb& _aabb, const Capsule& _capsule)
	{
		Vec3 pos(InitNone);
		Vec3 posAabb(InitNone);
		closestPoints(getAxis(_capsule), _aabb, pos, posAabb);

		return distanceSq(pos, posAabb) <= square(_capsule.radius);
	}

	bool overlap(const Aabb& _aabb, const Cone& _cone)
	{
		return overlapAround(_aabb, _cone);
	}

	bool overlap(const Aabb& _aabb, const Disk& _disk)
	{
		const Vec3 pos = closestPoint(_aabb, _disk.center);

		if (distanceSq(_disk.center, pos) > square(_disk.radius) )
		{
			return false;
		}

		Plane plane(InitNone);
		calcPlane(plane, _disk.normal, _disk.center);

		return overlap(_aabb, plane)
			&& (findCommonPoint(_disk, _aabb, pos)
			||  overlapConvex(_aabb, _disk, pos, _disk.center) )
			;
	}

	bool overlap(const Aabb& _aabb, const Obb& _obb)
	{
		// Reference(s):
		//
		// - Real-Time Collision Detection, Christer Ericson, 4.4.1 OBB-OBB Intersection

		const Vec3 extents = getExtents(_aabb);
		const Vec3 pos     = sub(getRow(_obb, 3), getCenter(_aabb) );
		const Vec3 axis[]  = { getRow(_obb, 0), getRow(_obb, 1), getRow(_obb, 2) };
		const Vec3 abs0    = abs(axis[0]);
		const Vec3 abs1    = abs(axis[1]);
		const Vec3 abs2    = abs(axis[2]);
		const Vec3 apart   = abs(pos);

		if (apart.x > extents.x + abs0.x + abs1.x + abs2.x
		||  apart.y > extents.y + abs0.y + abs1.y + abs2.y
		||  apart.z > extents.z + abs0.z + abs1.z + abs2.z)
		{
			return false;
		}

		const Vec3 lenSq = { dot(axis[0], axis[0]), dot(axis[1], axis[1]), dot(axis[2], axis[2]) };

		if (kFloatSmallest >= min(lenSq.x, lenSq.y, lenSq.z) )
		{
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				const Vec3 side = cross(axis[ii], axis[(ii + 1)%3]);

				if (abs(dot(pos, side) ) > dot(extents, abs(side) ) + abs(dot(axis[(ii + 2)%3], side) ) )
				{
					return false;
				}
			}
		}

		if (abs(dot(pos, axis[0]) ) > dot(extents, abs0) + lenSq.x
		||  abs(dot(pos, axis[1]) ) > dot(extents, abs1) + lenSq.y
		||  abs(dot(pos, axis[2]) ) > dot(extents, abs2) + lenSq.z)
		{
			return false;
		}

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const Vec3 a0 = axis[ii];
			const Vec3 a1 = axis[(ii + 1)%3];
			const Vec3 a2 = axis[(ii + 2)%3];
			const Vec3 ab = abs(a0);

			if (abs(pos.z*a0.y - pos.y*a0.z) > extents.y*ab.z + extents.z*ab.y + abs(a1.z*a0.y - a1.y*a0.z) + abs(a2.z*a0.y - a2.y*a0.z)
			||  abs(pos.x*a0.z - pos.z*a0.x) > extents.x*ab.z + extents.z*ab.x + abs(a1.x*a0.z - a1.z*a0.x) + abs(a2.x*a0.z - a2.z*a0.x)
			||  abs(pos.y*a0.x - pos.x*a0.y) > extents.x*ab.y + extents.y*ab.x + abs(a1.y*a0.x - a1.x*a0.y) + abs(a2.y*a0.x - a2.x*a0.y) )
			{
				return false;
			}
		}

		return true;
	}

	bool overlap(const Capsule& _capsule, const Vec3& _pos)
	{
		const Vec3 pos = closestPoint(LineSegment{_capsule.pos, _capsule.end}, _pos);
		return overlap(Sphere{pos, _capsule.radius}, _pos);
	}

	bool overlap(const Capsule& _capsule, const Plane& _plane)
	{
		return distance(_plane, LineSegment{_capsule.pos, _capsule.end}) <= _capsule.radius;
	}

	bool overlap(const Capsule& _capsuleA, const Capsule& _capsuleB)
	{
		float ta, tb;
		if (!intersect(ta, tb, {_capsuleA.pos, _capsuleA.end}, {_capsuleB.pos, _capsuleB.end}) )
		{
			return isNearZero(sub(_capsuleA.end, _capsuleA.pos) )
				? overlap(_capsuleB, Sphere{_capsuleA.pos, _capsuleA.radius})
				: overlap(_capsuleA, Sphere{_capsuleB.pos, _capsuleB.radius})
				;
		}

		if (0.0f <= ta
		&&  1.0f >= ta
		&&  0.0f <= tb
		&&  1.0f >= tb)
		{
			const Vec3 ad = sub(_capsuleA.end, _capsuleA.pos);
			const Vec3 bd = sub(_capsuleB.end, _capsuleB.pos);

			return overlap(
				  Sphere{mad(ad, ta, _capsuleA.pos), _capsuleA.radius}
				, Sphere{mad(bd, tb, _capsuleB.pos), _capsuleB.radius}
				);
		}

		if (0.0f <= ta
		&&  1.0f >= ta)
		{
			return overlap(_capsuleA, Sphere{0.0f >= tb ? _capsuleB.pos : _capsuleB.end, _capsuleB.radius});
		}

		if (0.0f <= tb
		&&  1.0f >= tb)
		{
			return overlap(_capsuleB, Sphere{0.0f >= ta ? _capsuleA.pos : _capsuleA.end, _capsuleA.radius});
		}

		const Vec3 pa = 0.0f > ta ? _capsuleA.pos : _capsuleA.end;
		const Vec3 pb = 0.0f > tb ? _capsuleB.pos : _capsuleB.end;
		const Vec3 closestA = closestPoint(LineSegment{_capsuleA.pos, _capsuleA.end}, pb);
		const Vec3 closestB = closestPoint(LineSegment{_capsuleB.pos, _capsuleB.end}, pa);

		if (dot(closestA, pb) <= dot(closestB, pa) )
		{
			return overlap(_capsuleA, Sphere{closestB, _capsuleB.radius});
		}

		return overlap(_capsuleB, Sphere{closestA, _capsuleA.radius});
	}

	bool overlap(const Cone& _cone, const Vec3& _pos)
	{
		const Vec3  axis  = sub(_cone.end, _cone.pos);
		const Vec3  pos   = sub(_pos, _cone.pos);
		const float lenSq = dot(axis, axis);
		const float along = dot(axis, pos);

		if (0.0f  > along
		||  lenSq < along)
		{
			return false;
		}

		const float tt = divSafe(along, lenSq);
		return distanceSq(pos, mul(axis, tt) ) <= square(lerp(_cone.radius, 0.0f, tt) );
	}

	bool overlap(const Cone& _cone, const Cylinder& _cylinder)
	{
		return overlapAround(_cone, _cylinder);
	}

	bool overlap(const Cone& _cone, const Capsule& _capsule)
	{
		return overlapAround(_cone, _capsule);
	}

	bool overlap(const Cone& _coneA, const Cone& _coneB)
	{
		return overlapAround(_coneA, _coneB);
	}

	bool overlap(const Cone& _cone, const Disk& _disk)
	{
		Plane plane(InitNone);
		calcPlane(plane, _disk.normal, _disk.center);

		const Vec3 pos = closestPoint(getAxis(_cone), _disk.center);

		return overlap(plane, _cone)
			&& (findCommonPoint(_disk, _cone, pos)
			||  overlapConvex(_cone, _disk, pos, _disk.center) )
			;
	}

	bool overlap(const Cone& _cone, const Obb& _obb)
	{
		return overlapBox(_obb, _cone);
	}

	bool overlap(const Cylinder& _cylinder, const Vec3& _pos)
	{
		const Vec3  axis  = sub(_cylinder.end, _cylinder.pos);
		const Vec3  pos   = sub(_pos, _cylinder.pos);
		const float lenSq = dot(axis, axis);
		const float along = dot(axis, pos);

		if (0.0f  > along
		||  lenSq < along)
		{
			return false;
		}

		return distanceSq(pos, mul(axis, divSafe(along, lenSq) ) ) <= square(_cylinder.radius);
	}

	bool overlap(const Cylinder& _cylinder, const Sphere& _sphere)
	{
		const Vec3  axis   = sub(_cylinder.end, _cylinder.pos);
		const Vec3  pos    = sub(_sphere.center, _cylinder.pos);
		const float lenSq  = dot(axis, axis);
		const float tt     = divSafe(dot(axis, pos), lenSq);
		const float past   = tt - clamp(tt, 0.0f, 1.0f);
		const Vec3  radial = nms(axis, tt, pos);

		return square(past)*lenSq + square(max(length(radial) - _cylinder.radius, 0.0f) ) <= square(_sphere.radius);
	}

	bool overlap(const Cylinder& _cylinder, const Aabb& _aabb)
	{
		return overlapAround(_aabb, _cylinder);
	}

	bool overlap(const Cylinder& _cylinder, const Plane& _plane)
	{
		const float distPos = distance(_plane, _cylinder.pos);
		const float distEnd = distance(_plane, _cylinder.end);

		if (distPos * distEnd < 0.0f)
		{
			return true;
		}

		const Vec3  axis    = sub(_cylinder.end, _cylinder.pos);
		const float lenSq   = dot(axis, axis);
		const float cosA    = (lenSq > 0.0f) ? dot(axis, _plane.normal) / sqrt(lenSq) : 0.0f;
		const float sinA    = sqrtSafe(1.0f - cosA * cosA);
		const float diskExt = _cylinder.radius * sinA;

		return min(abs(distPos), abs(distEnd) ) <= diskExt;
	}

	bool overlap(const Cylinder& _cylinderA, const Cylinder& _cylinderB)
	{
		return overlapAround(_cylinderA, _cylinderB);
	}

	bool overlap(const Cylinder& _cylinder, const Capsule& _capsule)
	{
		return overlapAround(_cylinder, _capsule);
	}

	bool overlap(const Cylinder& _cylinder, const Disk& _disk)
	{
		Plane plane(InitNone);
		calcPlane(plane, _disk.normal, _disk.center);

		const Vec3 pos = closestPoint(getAxis(_cylinder), _disk.center);

		return overlap(plane, _cylinder)
			&& (findCommonPoint(_disk, _cylinder, pos)
			||  overlapConvex(_cylinder, _disk, pos, _disk.center) )
			;
	}

	bool overlap(const Cylinder& _cylinder, const Obb& _obb)
	{
		return overlapBox(_obb, _cylinder);
	}

	bool overlap(const Disk& _disk, const Vec3& _pos)
	{
		Plane plane(InitNone);
		calcPlane(plane, _disk.normal, _disk.center);

		if (!isNearZero(distance(plane, _pos) ) )
		{
			return false;
		}

		return distanceSq(_disk.center, _pos) <= square(_disk.radius);
	}

	bool overlap(const Disk& _disk, const Plane& _plane)
	{
		const float cosA   = dot(_disk.normal, _plane.normal);
		const float extent = _disk.radius * sqrtSafe(1.0f - square(cosA) );

		return abs(distance(_plane, _disk.center) ) <= extent;
	}

	bool overlap(const Disk& _disk, const Capsule& _capsule)
	{
		const Vec3 pos = closestPoint(getAxis(_capsule), _disk.center);

		if (distanceSq(pos, _disk.center) > square(_disk.radius + _capsule.radius) )
		{
			return false;
		}

		Plane plane(InitNone);
		calcPlane(plane, _disk.normal, _disk.center);

		return overlap(_capsule, plane)
			&& (findCommonPoint(_disk, _capsule, pos)
			||  overlapConvex(_disk, _capsule, _disk.center, pos) )
			;
	}

	bool overlap(const Disk& _diskA, const Disk& _diskB)
	{
		const Vec3  dir    = sub(_diskB.center, _diskA.center);
		const float radius = _diskA.radius + _diskB.radius;
		const float distSq = dot(dir, dir);

		if (distSq > square(radius) )
		{
			return false;
		}

		const Vec3  line   = cross(_diskA.normal, _diskB.normal);
		const float lineSq = dot(line, line);
		const float dist   = dot(_diskB.normal, dir);

		if (1.0e-10f >= lineSq)
		{
			return abs(dist) <= radius*1.0e-5f;
		}

		const float invLineSq = 1.0f/lineSq;
		const float along     = dot(dir, line)*invLineSq;
		const Vec3  nearA     = mul(cross(line, _diskA.normal), dist*invLineSq);
		const Vec3  nearB     = sub(mad(line, along, nearA), dir);
		const float la        = square(_diskA.radius) - dot(nearA, nearA);
		const float lb        = square(_diskB.radius) - dot(nearB, nearB);

		return 0.0f <= la
			&& 0.0f <= lb
			&& abs(along)*sqrt(lineSq) <= sqrt(la) + sqrt(lb)
			;
	}

	bool overlap(const Disk& _disk, const Obb& _obb)
	{
		return overlapBox(_obb, _disk);
	}

	bool overlap(const Obb& _obb, const Vec3& _pos)
	{
		const Vec3 center = getRow(_obb, 3);
		const Vec3 d = sub(_pos, center);

		const Vec3 ax = getRow(_obb, 0);
		const Vec3 ay = getRow(_obb, 1);
		const Vec3 az = getRow(_obb, 2);

		const Vec3 lenSq = { dot(ax, ax), dot(ay, ay), dot(az, az) };

		if (kFloatSmallest >= min(lenSq.x, lenSq.y, lenSq.z) )
		{
			return isNearZero(distance(_pos, closestPoint(_obb, _pos) ) );
		}

		return abs(dot(d, ax) ) <= lenSq.x
			&& abs(dot(d, ay) ) <= lenSq.y
			&& abs(dot(d, az) ) <= lenSq.z
			;
	}

	bool overlap(const Obb& _obb, const Plane& _plane)
	{
		const float radius = 0.0f
			+ abs(dot(_plane.normal, getRow(_obb, 0) ) )
			+ abs(dot(_plane.normal, getRow(_obb, 1) ) )
			+ abs(dot(_plane.normal, getRow(_obb, 2) ) )
			;

		return abs(distance(_plane, getRow(_obb, 3) ) ) <= radius;
	}

	bool overlap(const Obb& _obb, const Capsule& _capsule)
	{
		return overlapBox(_obb, _capsule);
	}

	bool overlap(const Obb& _obbA, const Obb& _obbB)
	{
		return overlapBox(_obbA, _obbB);
	}

	bool overlap(const Plane& _plane, const LineSegment& _line)
	{
		return isNearZero(distance(_plane, _line) );
	}

	bool overlap(const Plane& _plane, const Vec3& _pos)
	{
		return isNearZero(distance(_plane, _pos) );
	}

	bool overlap(const Plane& _planeA, const Plane& _planeB)
	{
		const Vec3  dir = cross(_planeA.normal, _planeB.normal);
		const float len = length(dir);

		if (!isNearZero(len) )
		{
			return true;
		}

		return isNearZero(distance(_planeA, mul(_planeB.normal, -_planeB.dist) ) );
	}

	bool overlap(const Plane& _plane, const Cone& _cone)
	{
		const Vec3  axis   = normalize(sub(_cone.end, _cone.pos) );
		const float extent = _cone.radius * sqrtSafe(1.0f - square(dot(axis, _plane.normal) ) );
		const float base   = distance(_plane, _cone.pos);
		const float tip    = distance(_plane, _cone.end);

		return 0.0f >= min(base - extent, tip)
			&& 0.0f <= max(base + extent, tip)
			;
	}

	bool overlap(const Sphere& _sphere, const Vec3& _pos)
	{
		const float distSq   = distanceSq(_sphere.center, _pos);
		const float radiusSq = square(_sphere.radius);
		return distSq <= radiusSq;
	}

	bool overlap(const Sphere& _sphereA, const Sphere& _sphereB)
	{
		const float distSq   = distanceSq(_sphereA.center, _sphereB.center);
		const float radiusSq = square(_sphereA.radius + _sphereB.radius);
		return distSq <= radiusSq;
	}

	bool overlap(const Sphere& _sphere, const Aabb& _aabb)
	{
		const Vec3 pos = closestPoint(_aabb, _sphere.center);
		return overlap(_sphere, pos);
	}

	bool overlap(const Sphere& _sphere, const Plane& _plane)
	{
		return abs(distance(_plane, _sphere.center) ) <= _sphere.radius;
	}

	bool overlap(const Sphere& _sphere, const Triangle& _triangle)
	{
		return overlap(_sphere, closestPoint(_triangle, _sphere.center) );
	}

	bool overlap(const Sphere& _sphere, const Capsule& _capsule)
	{
		const Vec3 pos = closestPoint(LineSegment{_capsule.pos, _capsule.end}, _sphere.center);
		return overlap(_sphere, Sphere{pos, _capsule.radius});
	}

	bool overlap(const Sphere& _sphere, const Cone& _cone)
	{
		const Vec3  axis  = sub(_cone.end, _cone.pos);
		const Vec3  pos   = sub(_sphere.center, _cone.pos);
		const float lenSq = dot(axis, axis);
		const float len   = sqrt(lenSq);
		const float tt    = divSafe(dot(axis, pos), lenSq);

		const float along    = tt*len;
		const float away     = length(nms(axis, tt, pos) );
		const float radiusSq = square(_sphere.radius);

		if (square(along) + square(max(away - _cone.radius, 0.0f) ) <= radiusSq)
		{
			return true;
		}

		if (0.0f > along)
		{
			return false;
		}

		const float side = along*_cone.radius + (away - _cone.radius)*len;

		if (0.0f >= side)
		{
			return true;
		}

		const float sideSq = lenSq + square(_cone.radius);
		const float ts     = clamp(divSafe(along*len - (away - _cone.radius)*_cone.radius, sideSq), 0.0f, 1.0f);

		return square(along - ts*len) + square(away - _cone.radius*(1.0f - ts) ) <= radiusSq;
	}

	bool overlap(const Sphere& _sphere, const Disk& _disk)
	{
		const Vec3  pos    = sub(_sphere.center, _disk.center);
		const float along  = dot(_disk.normal, pos);
		const Vec3  radial = nms(_disk.normal, along, pos);

		return square(along) + square(max(length(radial) - _disk.radius, 0.0f) ) <= square(_sphere.radius);
	}

	bool overlap(const Sphere& _sphere, const Obb& _obb)
	{
		const Vec3 pos = closestPoint(_obb, _sphere.center);
		return overlap(_sphere, pos);
	}

	bool overlap(const Triangle& _triangle, const Vec3& _pos)
	{
		Plane plane(InitNone);
		calcPlane(plane, _triangle);

		if (!isNearZero(distance(plane, _pos) ) )
		{
			return false;
		}

		const Vec3 uvw = barycentric(_triangle, _pos);

		return uvw.x >= 0.0f
			&& uvw.y >= 0.0f
			&& uvw.z >= 0.0f
			;
	}

	bool overlap(const Triangle& _triangle, const Plane& _plane)
	{
		const float dist0 = distance(_plane, _triangle.v0);
		const float dist1 = distance(_plane, _triangle.v1);
		const float dist2 = distance(_plane, _triangle.v2);

		const float minDist = min(dist0, dist1, dist2);
		const float maxDist = max(dist0, dist1, dist2);

		return 0.0f >= minDist
			&& 0.0f <= maxDist
			;
	}

	static LineSegment getLongestEdge(const Triangle& _triangle)
	{
		const float d01 = distanceSq(_triangle.v0, _triangle.v1);
		const float d12 = distanceSq(_triangle.v1, _triangle.v2);
		const float d20 = distanceSq(_triangle.v2, _triangle.v0);

		return d01 >= max(d12, d20)
			? LineSegment{ _triangle.v0, _triangle.v1 }
			: d12 >= d20
			? LineSegment{ _triangle.v1, _triangle.v2 }
			: LineSegment{ _triangle.v2, _triangle.v0 }
			;
	}

	static bool overlapLines(const Triangle& _triangleA, const Triangle& _triangleB)
	{
		return isNearZero(distanceSq(getLongestEdge(_triangleA), getLongestEdge(_triangleB) ) );
	}

	bool overlap(const Triangle& _triangleA, const Triangle& _triangleB)
	{
		const Vec3 va[] = { Vec3(0.0f), sub(_triangleA.v1, _triangleA.v0), sub(_triangleA.v2, _triangleA.v0) };
		const Vec3 vb[] = { sub(_triangleB.v0, _triangleA.v0), sub(_triangleB.v1, _triangleA.v0), sub(_triangleB.v2, _triangleA.v0) };

		const auto separates = [&](const Vec3& _axis)
		{
			const float a1 = dot(_axis, va[1]);
			const float a2 = dot(_axis, va[2]);
			const float b0 = dot(_axis, vb[0]);
			const float b1 = dot(_axis, vb[1]);
			const float b2 = dot(_axis, vb[2]);

			return min(0.0f, a1, a2) > max(b0, b1, b2)
				|| max(0.0f, a1, a2) < min(b0, b1, b2)
				;
		};

		const Vec3 edgeA[] = { va[1], sub(va[2], va[1]), va[2] };
		const Vec3 edgeB[] = { sub(vb[1], vb[0]), sub(vb[2], vb[1]), sub(vb[0], vb[2]) };

		const Vec3 normalA = cross(edgeA[0], edgeA[1]);
		const Vec3 normalB = cross(edgeB[0], edgeB[1]);

		if (separates(normalA)
		||  separates(normalB) )
		{
			return false;
		}

		const float lenSqA = dot(normalA, normalA);
		const float lenSqB = dot(normalB, normalB);
		const Vec3  line   = cross(normalA, normalB);
		const float lineSq = dot(line, line);

		if (lineSq <= 1.0e-6f*lenSqA*lenSqB)
		{
			const Vec3 normal = lenSqA > lenSqB ? normalA : normalB;

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				if (separates(cross(normal, edgeA[ii]) )
				||  separates(cross(normal, edgeB[ii]) ) )
				{
					return false;
				}
			}

			if (0.0f == max(lenSqA, lenSqB) )
			{
				return overlapLines(_triangleA, _triangleB);
			}

			if (0.0f < min(lenSqA, lenSqB)
			&&  lineSq <= 1.0e-10f*lenSqA*lenSqB)
			{
				return true;
			}
		}

		for (const Vec3& ea : edgeA)
		{
			for (const Vec3& eb : edgeB)
			{
				if (separates(cross(ea, eb) ) )
				{
					return false;
				}
			}
		}

		return true;
	}

	bool overlap(const Triangle& _triangle, const Cylinder& _cylinder)
	{
		if (isApart(_triangle, _cylinder) )
		{
			return false;
		}

		const Vec3 pos = closestPoint(getAxis(_cylinder), _triangle.v0);

		return findCommonPoint(_triangle, _cylinder, pos)
			|| overlapConvex(_triangle, _cylinder, closestPoint(_triangle, pos), pos)
			;
	}

	bool overlap(const Triangle& _triangle, const Capsule& _capsule)
	{
		Aabb aabb;
		toAabb(aabb, _triangle);
		aabbExpand(aabb, _capsule.radius);

		if (!overlap(aabb, Aabb{ min(_capsule.pos, _capsule.end), max(_capsule.pos, _capsule.end) }) )
		{
			return false;
		}

		const LineSegment axis     = getAxis(_capsule);
		const float       radiusSq = square(_capsule.radius);

		const Vec3  e01    = sub(_triangle.v1, _triangle.v0);
		const Vec3  e02    = sub(_triangle.v2, _triangle.v0);
		const Vec3  normal = cross(e01, e02);
		const float lenSq  = dot(normal, normal);
		const float d0     = dot(normal, sub(axis.pos, _triangle.v0) );
		const float d1     = dot(normal, sub(axis.end, _triangle.v0) );

		if (0.0f < d0*d1
		&&  min(square(d0), square(d1) ) > radiusSq*lenSq
		&&  lenSq > 1.0e-8f*dot(e01, e01)*dot(e02, e02) )
		{
			return false;
		}

		const Vec3  middle = getPointAt(axis, clamp(divSafe(d0, d0 - d1), 0.0f, 1.0f) );

		return distanceSq(middle,   closestPoint(_triangle, middle)   ) <= radiusSq
			|| distanceSq(axis.pos, closestPoint(_triangle, axis.pos) ) <= radiusSq
			|| distanceSq(axis.end, closestPoint(_triangle, axis.end) ) <= radiusSq
			|| distanceSq(axis, { _triangle.v0, _triangle.v1 }) <= radiusSq
			|| distanceSq(axis, { _triangle.v1, _triangle.v2 }) <= radiusSq
			|| distanceSq(axis, { _triangle.v2, _triangle.v0 }) <= radiusSq
			;
	}

	bool overlap(const Triangle& _triangle, const Cone& _cone)
	{
		if (isApart(_triangle, _cone) )
		{
			return false;
		}

		const Vec3 pos = closestPoint(getAxis(_cone), _triangle.v0);

		return findCommonPoint(_triangle, _cone, pos)
			|| overlapConvex(_triangle, _cone, closestPoint(_triangle, pos), pos)
			;
	}

	bool overlap(const Triangle& _triangle, const Disk& _disk)
	{
		const Vec3 va = sub(_triangle.v0, _disk.center);
		const Vec3 vb = sub(_triangle.v1, _disk.center);
		const Vec3 vc = sub(_triangle.v2, _disk.center);

		const float da = dot(_disk.normal, va);
		const float db = dot(_disk.normal, vb);
		const float dc = dot(_disk.normal, vc);

		if (0.0f < min(da, db, dc)
		||  0.0f > max(da, db, dc) )
		{
			return false;
		}

		const float radiusSq = square(_disk.radius);

		if (max(abs(da), abs(db), abs(dc) ) <= _disk.radius*1.0e-5f)
		{
			return distanceSq(closestPoint(_triangle, _disk.center), _disk.center) <= radiusSq;
		}

		const bool below = 0.0f > min(da, db, dc);
		const bool sa    = below ? 0.0f > da : 0.0f >= da;
		const bool sb    = below ? 0.0f > db : 0.0f >= db;
		const bool sc    = below ? 0.0f > dc : 0.0f >= dc;

		const Vec3* v0 = &va;
		const Vec3* v1 = &vb;
		const Vec3* v2 = &vc;
		float d0 = da;
		float d1 = db;
		float d2 = dc;

		if (sa == sc)
		{
			v0 = &vb; v1 = &vc; v2 = &va;
			d0 =  db; d1 =  dc; d2 =  da;
		}
		else if (sa == sb)
		{
			v0 = &vc; v1 = &va; v2 = &vb;
			d0 =  dc; d1 =  da; d2 =  db;
		}

		const LineSegment cut =
		{
			lerp(*v0, *v1, clamp(divSafe(d0, d0 - d1), 0.0f, 1.0f) ),
			lerp(*v0, *v2, clamp(divSafe(d0, d0 - d2), 0.0f, 1.0f) ),
		};

		const Vec3 pos = closestPoint(cut, Vec3(0.0f) );
		return dot(pos, pos) <= radiusSq;
	}

	bool overlap(const Triangle& _triangle, const Obb& _obb)
	{
		return overlapBox(_obb, _triangle);
	}

} // namespace bx
