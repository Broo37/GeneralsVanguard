// W3DSoldierGun.cpp
// GeneralsX @feature The gun in a soldier's hands, in the picture of a unit's eyes. Drawing only: it reads what
// gxGunWanted tells and never touches the game's logic. The corners are lit here and drawn without a texture, through a
// camera of its own that stands still, in the nearest sliver of the depth range: no wall or hill cuts into the gun.

#include "W3DDevice/GameClient/W3DSoldierGun.h"
#include "W3DDevice/GameClient/GXGunModels.h"

#include <chrono>
#include <cmath>
#include <utility>
#include <vector>

#include "Common/GlobalData.h"
#include "GameClient/GXGunView.h"
#include "GameClient/GXPhotoMode.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/vertmaterial.h"

using namespace GXGunRule;

static_assert(sizeof(GXGunModels::GUNS) / sizeof(GXGunModels::GUNS[0]) == KIND_COUNT - 1, "a model for every kind of gun");

namespace
{

constexpr float TALL = 0.3755f;				///< half the height of the gun's picture at distance 1 (62 degrees wide at 16 : 10)

struct Point { float x, y, z; unsigned int colour; };		///< x right, y up, z towards the eye

std::vector<Point> s_points;
std::vector<unsigned short> s_index;

Hold s_hold;
ObjectID s_unit = INVALID_ID;
Kind s_gun = NONE;
UnsignedInt s_shotFrame = 0;
float s_x = 0.0f, s_y = 0.0f, s_heading = 0.0f, s_tilt = 0.0f;
float s_fireTurn = 0.0f;
std::chrono::steady_clock::time_point s_last;

unsigned int packed(float r, float g, float b, float a = 255.0f)
{
	const auto c = [](float v) { return (unsigned int)(v <= 0.0f ? 0.0f : v >= 255.0f ? 255.0f : v); };
	return (c(a) << 24) | (c(r) << 16) | (c(g) << 8) | c(b);
}

enum Look { SOLID, SEE_THROUGH, GLOW };

void drawPoints(Look look)
{
	const int points = (int)s_points.size(), corners = (int)s_index.size();
	if (points == 0 || corners == 0 || points > 65535)
		return;
	ShaderClass shader;
	shader.Set_Depth_Compare(ShaderClass::PASS_LEQUAL);
	shader.Set_Depth_Mask(look == SOLID ? ShaderClass::DEPTH_WRITE_ENABLE : ShaderClass::DEPTH_WRITE_DISABLE);
	shader.Set_Cull_Mode(ShaderClass::CULL_MODE_DISABLE);
	shader.Set_Texturing(ShaderClass::TEXTURING_DISABLE);
	shader.Set_Fog_Func(ShaderClass::FOG_DISABLE);
	shader.Set_Primary_Gradient(ShaderClass::GRADIENT_MODULATE);
	shader.Set_Src_Blend_Func(look == SEE_THROUGH ? ShaderClass::SRCBLEND_SRC_ALPHA : ShaderClass::SRCBLEND_ONE);
	shader.Set_Dst_Blend_Func(look == SOLID ? ShaderClass::DSTBLEND_ZERO
		: look == GLOW ? ShaderClass::DSTBLEND_ONE : ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA);
	Matrix4x4 identity(true);
	DX8Wrapper::Set_Transform(D3DTS_WORLD, identity);
	DX8Wrapper::Set_Shader(shader);
	DX8Wrapper::Set_Texture(0, nullptr);
	DX8Wrapper::Set_Texture(1, nullptr);
	VertexMaterialClass *material = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);
	DX8Wrapper::Set_Material(material);
	REF_PTR_RELEASE(material);

	DynamicVBAccessClass vb(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, (unsigned short)points);
	DynamicIBAccessClass ib(BUFFER_TYPE_DYNAMIC_DX8, (unsigned short)corners);
	{
		DynamicVBAccessClass::WriteLockClass lock(&vb);
		VertexFormatXYZNDUV2 *v = lock.Get_Formatted_Vertex_Array();
		DynamicIBAccessClass::WriteLockClass lockIndex(&ib);
		unsigned short *i = lockIndex.Get_Index_Array();
		if (v == nullptr || i == nullptr)
			return;
		for (const Point &p : s_points)
		{
			v->x = p.x; v->y = p.y; v->z = p.z;
			v->nx = 0.0f; v->ny = 0.0f; v->nz = 1.0f;
			v->diffuse = p.colour;
			v->u1 = v->v1 = v->u2 = v->v2 = 0.0f;
			++v;
		}
		for (const unsigned short at : s_index)
			*i++ = at;
	}
	DX8Wrapper::Set_Index_Buffer(ib, 0);
	DX8Wrapper::Set_Vertex_Buffer(vb);
	DX8Wrapper::Draw_Triangles(0, (unsigned short)(corners / 3), 0, (unsigned short)points);
}

/// The place of the gun as three turns and a step; from the gun's own space (x ahead, y left, z up) to the picture's.
struct Turned
{
	float m[3][3];
	Place at;

	explicit Turned(const Place &p) : at(p)
	{
		const float cr = cosf(p.roll), sr = sinf(p.roll), cn = cosf(p.nose), sn = sinf(p.nose), cy = cosf(p.yaw), sy = sinf(p.yaw);
		// round the barrel, then the nose, then the side
		const float a[3][3] = { { cn, -sn * sr, -sn * cr }, { 0.0f, cr, -sr }, { sn, cn * sr, cn * cr } };
		for (int c = 0; c < 3; ++c)
		{
			m[0][c] = cy * a[0][c] - sy * a[1][c];
			m[1][c] = sy * a[0][c] + cy * a[1][c];
			m[2][c] = a[2][c];
		}
	}
	Vector3 way(float x, float y, float z) const
	{
		return Vector3(m[0][0] * x + m[0][1] * y + m[0][2] * z, m[1][0] * x + m[1][1] * y + m[1][2] * z, m[2][0] * x + m[2][1] * y + m[2][2] * z);
	}
	Vector3 point(float x, float y, float z) const { return way(x, y, z) + Vector3(at.ahead, at.left, at.up); }
};

Vector3 unitLong(const Vector3 &v)
{
	const float length = sqrtf(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
	return length > 0.0001f ? v / length : Vector3(0.0f, 0.0f, 1.0f);
}

float dot(const Vector3 &a, const Vector3 &b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }

void drawGun(const GXGunView &view, const GXGunModels::Gun &gun, const Turned &hands, const CameraClass &world)
{
	const Int tod = TheGlobalData->m_timeOfDay >= TIME_OF_DAY_FIRST && TheGlobalData->m_timeOfDay < TIME_OF_DAY_COUNT
		? (Int)TheGlobalData->m_timeOfDay : (Int)TIME_OF_DAY_AFTERNOON;
	const GlobalData::TerrainLighting &map = TheGlobalData->m_terrainObjectsLighting[tod][0];
	const auto strength = [](float ambient, float diffuse) { return GXGunRule::within((ambient + 0.75f * diffuse) / 1.1f - 0.8f, 0.45f) + 0.8f; };
	float day[3] = { strength(map.ambient.red, map.diffuse.red), strength(map.ambient.green, map.diffuse.green),
		strength(map.ambient.blue, map.diffuse.blue) };
	const float grey = (day[0] + day[1] + day[2]) / 3.0f;
	for (float &d : day)
		d = grey + (d - grey) * 0.4f;		// a hint of the map's colour: the whole of it turns white paint orange

	// half a lamp over the shoulder, half the map's sun, so the light on the gun moves when the player turns
	const Matrix3D &eye = world.Get_Transform();
	const Vector3 right = eye.Get_X_Vector(), up = eye.Get_Y_Vector(), back = eye.Get_Z_Vector();
	const Vector3 toSun = unitLong(Vector3(-map.lightPos.x, -map.lightPos.y, -map.lightPos.z));
	const Vector3 sun = unitLong(Vector3(-0.35f, 0.45f, 0.82f) + Vector3(-dot(toSun, back), -dot(toSun, right), dot(toSun, up)) * 0.6f);

	const float turnC = cosf(s_hold.spin), turnS = sinf(s_hold.spin);
	const bool spins = view.gun == MINIGUN;
	s_points.resize(gun.cornerCount);
	for (int i = 0; i < gun.cornerCount; ++i)
	{
		const GXGunModels::Corner &c = gun.corners[i];
		float x = c.x / 256.0f, y = c.y / 256.0f, z = c.z / 256.0f, nx = c.nx / 127.0f, ny = c.ny / 127.0f, nz = c.nz / 127.0f;
		if (spins && i >= gun.spinFrom)
		{
			const float oy = y - gun.spinY, oz = z - gun.spinZ, my = ny;
			y = gun.spinY + oy * turnC - oz * turnS;
			z = gun.spinZ + oy * turnS + oz * turnC;
			ny = my * turnC - nz * turnS;
			nz = my * turnS + nz * turnC;
		}
		const Vector3 p = hands.point(x, y, z), n = hands.way(nx, ny, nz);
		float rgb[3] = { (float)c.r, (float)c.g, (float)c.b };
		const int group = c.shine >> 6;
		if (view.toxic && (group == 0 || group == 3) && c.r > c.g + 30)
			std::swap(rgb[0], rgb[1]);
		if (group != 3)
		{
			if (group != 0)
				for (int k = 0; k < 3; ++k)
					rgb[k] *= (group == 1 ? view.sleeve : view.hands)[k] / 200.0f;
			const float shine = (c.shine & 63) / 63.0f;
			const Vector3 toEye = unitLong(p * -1.0f);
			const float facing = dot(n, sun), glint = dot(n, unitLong(toEye + sun)), side = 1.0f - fabsf(dot(n, toEye));
			const float light = 0.46f + 0.16f * n.Z + (facing > 0.0f ? 0.62f * facing : 0.0f);
			const float extra = shine * ((glint > 0.0f ? powf(glint, 24.0f) * 120.0f : 0.0f) + side * side * side * 38.0f);
			for (int k = 0; k < 3; ++k)
				rgb[k] = (rgb[k] * light + extra) * day[k];
		}
		s_points[i] = { -p.Y, p.Z, -p.X, packed(rgb[0], rgb[1], rgb[2]) };
	}
	// the rocket leaves the tube with the shot
	const int count = view.gun == LAUNCHER && !view.loaded ? gun.indexSpinFrom : gun.indexCount;
	s_index.assign(gun.index, gun.index + count);
	drawPoints(SOLID);
}

void drawFire(const GXGunView &view, const GXGunModels::Gun &gun, const Turned &hands)
{
	if (s_hold.fire <= 0.0f || !showsFire(view.gun))
		return;
	const Vector3 at = hands.point(gun.muzzle[0], gun.muzzle[1], gun.muzzle[2]);
	const float left = s_hold.fire / FIRE_SECONDS;
	const float big = (view.gun == LAUNCHER ? 26.0f : view.gun == PISTOL ? 9.0f : 14.0f) * (0.6f + 0.4f * left);
	const bool blue = view.gun == LASER;
	const float glow = 150.0f + 105.0f * left;
	enum { SPIKES = 9 };
	s_points.clear();
	s_index.clear();
	s_points.push_back({ -at.Y, at.Z, -at.X, blue ? packed(glow * 0.6f, glow * 0.85f, glow) : packed(glow, glow * 0.86f, glow * 0.55f) });
	for (int i = 0; i < SPIKES * 2; ++i)
	{
		const float angle = s_fireTurn + ROUND * i / (SPIKES * 2);
		const float reach = big * ((i & 1) != 0 ? 0.34f : 0.7f + 0.3f * sinf(i * 2.4f + s_fireTurn * 5.0f));
		s_points.push_back({ -at.Y + cosf(angle) * reach, at.Z + sinf(angle) * reach, -at.X, 0 });
		s_index.insert(s_index.end(), { (unsigned short)0, (unsigned short)(1 + i), (unsigned short)(1 + (i + 1) % (SPIKES * 2)) });
	}
	drawPoints(GLOW);
}

/// Black all round a clear circle, and the thin lines of the scope.
void drawScope(float wide)
{
	constexpr float AT = 20.0f;
	constexpr int SIDES = 72;
	const float tall = AT * TALL, clear = tall * 0.90f, dark = tall * 0.94f, out = AT * wide * 1.5f + tall * 1.5f;
	s_points.clear();
	s_index.clear();
	for (int i = 0; i < SIDES; ++i)
	{
		const float x = cosf(ROUND * i / SIDES), y = sinf(ROUND * i / SIDES);
		s_points.push_back({ x * clear, y * clear, -AT, packed(0, 0, 0, 0) });
		s_points.push_back({ x * dark, y * dark, -AT, packed(0, 0, 0, 255) });
		s_points.push_back({ x * out, y * out, -AT, packed(0, 0, 0, 255) });
		const int a = i * 3, b = (i + 1) % SIDES * 3;
		for (int ring = 0; ring < 2; ++ring)
			for (const int k : { a + ring, a + ring + 1, b + ring + 1, a + ring, b + ring + 1, b + ring })
				s_index.push_back((unsigned short)k);
	}
	const auto bar = [&](float x0, float y0, float x1, float y1)
	{
		const unsigned short n = (unsigned short)s_points.size();
		const unsigned int ink = packed(0, 0, 0, 215);
		s_points.push_back({ x0, y0, -AT, ink });
		s_points.push_back({ x1, y0, -AT, ink });
		s_points.push_back({ x1, y1, -AT, ink });
		s_points.push_back({ x0, y1, -AT, ink });
		for (const int k : { 0, 1, 2, 0, 2, 3 })
			s_index.push_back((unsigned short)(n + k));
	};
	// thin near the middle, thick outside; the middle itself stays free for the cross
	const float thin = tall * 0.0022f, thick = tall * 0.010f, from = tall * 0.07f, step = tall * 0.45f;
	for (const float side : { -1.0f, 1.0f })
	{
		bar(side * from, -thin, side * step, thin);
		bar(side * step, -thick, side * dark, thick);
		bar(-thin, side * from, thin, side * step);
		bar(-thick, side * step, thick, side * dark);
	}
	drawPoints(SEE_THROUGH);
}

/// The time, the turn of the head and the steps since the last picture.
void moveHold(const GXGunView &view, const CameraClass &world)
{
	const auto time = std::chrono::steady_clock::now();
	const float passed = std::chrono::duration<float>(time - s_last).count();
	const Vector3 ahead = world.Get_Transform().Get_Z_Vector() * -1.0f;
	const float heading = atan2f(ahead.Y, ahead.X), tilt = asinf(GXGunRule::within(ahead.Z, 1.0f));
	const bool fresh = view.unit != s_unit || view.gun != s_gun || passed > 0.5f;
	if (fresh)
		s_hold = Hold();
	Now now = {};
	now.seconds = passed < 0.0f ? 0.0f : passed > 0.1f ? 0.1f : passed;
	if (!fresh && now.seconds > 0.0001f)
	{
		now.turnLeft = GXGunRule::within(remainderf(heading - s_heading, ROUND), 0.3f);
		now.turnUp = tilt - s_tilt;
		const float pace = sqrtf((view.x - s_x) * (view.x - s_x) + (view.y - s_y) * (view.y - s_y)) / now.seconds / 45.0f;
		now.pace = view.still ? 0.0f : pace > 1.0f ? 1.0f : pace;
		now.shot = view.shotFrame > s_shotFrame && view.shotFrame + 15 > view.frame;
	}
	now.aiming = view.aiming != FALSE;
	now.down = view.down;
	now.moves = view.moves != FALSE;
	now.kicks = view.kicks != FALSE;
	if (now.shot)
		s_fireTurn = remainderf(s_fireTurn + 2.1f, ROUND);
	step(s_hold, now);
	s_last = time;
	s_unit = view.unit;
	s_gun = view.gun;
	s_shotFrame = view.shotFrame;
	s_x = view.x;
	s_y = view.y;
	s_heading = heading;
	s_tilt = tilt;
}

}  // namespace

void W3DSoldierGun_Draw(CameraClass &world)
{
	GXGunView view = {};
	if (TheGlobalData == nullptr || !gxGunWanted(&view) || view.gun <= NONE || view.gun >= KIND_COUNT)
	{
		s_unit = INVALID_ID;
		return;
	}
	moveHold(view, world);

	const GXGunModels::Gun &gun = GXGunModels::GUNS[view.gun - 1];
	const float wide = TALL * world.Get_Aspect_Ratio();		// as tall on every screen
	CameraClass *camera = NEW_REF(CameraClass, (world));
	camera->Set_Transform(Matrix3D(true));
	camera->Set_View_Plane(2.0f * atanf(wide));
	camera->Set_Clip_Planes(1.0f, 300.0f);
	camera->Set_Depth_Range(0.0f, 0.02f);
	camera->Apply();
	if (view.scope && s_hold.aim > 0.8f)
		drawScope(wide);
	else
	{
		const Turned hands(placeOf(s_hold, gun.hip, gun.aim, gun.kick, view.size));
		drawGun(view, gun, hands, world);
		drawFire(view, gun, hands);
	}
	ShaderClass::Invalidate();
	REF_PTR_RELEASE(camera);
	world.Apply();
}
