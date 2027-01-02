/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 0 Hour Remastered contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GeneralsX: from Zero Hour Remastered's W3DModelDraw.cpp (see GameClient/GXBattlefieldLooks.h), in a file of its own.
#include "Common/GlobalData.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameLogic/Damage.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "W3DDevice/GameClient/Module/W3DModelDraw.h"
#include "W3DDevice/GameClient/W3DRemasterRagdollSim.h"
#include "WW3D2/hanim.h"
#include "WW3D2/hlod.h"
#include "WW3D2/htree.h"
#include "WW3D2/rendobj.h"
#include "WW3D2/ww3d.h"
#include "GameClient/GXBattlefieldLooks.h"

//-------------------------------------------------------------------------------------------------
// 0 Hour Remastered (ragdolls): Ragdolls = 1 makes dying infantry go limp and fall onto the terrain.
// DRAWING ONLY: the logic corpse, its death timing, position, removal and every logic value stay exactly as they
// are. A short while into the canned death animation the bones of THIS drawable's render object are taken over by a
// small verlet ragdoll (W3DRemasterRagdollSim.h) through Animatable3DObjClass::Remaster_Set_Pose (a pose override in
// the render hierarchy; the HTree, bones and animations are not changed). No random numbers: the per-body variation
// is a hash of the drawable ID. At most REMASTER_RAGDOLL_CAP at once; above that the stock animation plays.
//-------------------------------------------------------------------------------------------------
class W3DRemasterRagdoll
{
public:
	enum { WATCH = 0, LIMP = 1, OFF = 2 };
	RenderObjClass *robj;
	Int phase;
	UnsignedInt startMs;
	UnsignedInt lastMs;
	UnsignedInt prevSampleMs;
	Bool havePrev;
	Bool counted;
	Bool wasAirborne;
	Bool fell;	// moved up / down while above the ground (flung or dropped): wait until it is down
	Int boneCount;
	Real delayMs;
	Real accum;
	Real floorAbove;	// > 0: the corpse lies on a bridge / roof: floor = drawable height
	Real sink;	// how far the logic corpse has sunk below the ground (stock corpses sink away before removal)
	UnsignedInt limpStartMs;
	Int diag;	// 1..5: this is one of the first ragdolls, log its state once more after 1.5 s (0 = no)
	Vector3 lastObjPos;
	W3DRemasterRagdollSim::V3 prevPos[W3DRemasterRagdollSim::MAX_BONES];
	W3DRemasterRagdollSim sim;
	W3DRemasterRagdoll() : robj(nullptr), phase(WATCH), startMs(0), lastMs(0), prevSampleMs(0), havePrev(FALSE),
		counted(FALSE), wasAirborne(FALSE), fell(FALSE), boneCount(0), delayMs(0), accum(0), floorAbove(0), sink(0), limpStartMs(0), diag(0), lastObjPos(0, 0, 0) {}
};

static Int s_remasterRagdollActive = 0;	///< ragdolls in the LIMP phase right now
static const Int REMASTER_RAGDOLL_CAP = 32;
static const Real REMASTER_RAGDOLL_GRAVITY = 120.0f;	// world units / s^2 (a soldier is ~10 high)
static Int s_remasterRagdollStarted = 0;	///< for the release log (1st, 10th, 100th, 1000th)

static Bool remasterRagdollsOn()
{
	static Int s_on = -1;
	static const GXForgetSwitch s_again( &s_on );
	if (s_on < 0 && TheGlobalData != nullptr)
	{
		const Bool on = gxLooksSetting("Ragdolls", 1) != 0;	// GXHud.ini
		s_on = on ? 1 : 0;
		gxLooksLog("Ragdolls: %s (limp bodies for dying infantry, drawing only, at most %d at once)",
			on ? "On" : "Off", REMASTER_RAGDOLL_CAP);
	}
	return s_on > 0;
}

static float remasterRagdollGround(void *ctx, float x, float y)
{
	const float sink = (ctx != nullptr) ? *(const float *)ctx : 0.0f;	// a sinking corpse sinks into the ground
	return (TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : 0.0f) - sink;
}

// 0..1 from the drawable ID and a salt: per-body variation without touching any random number generator
static Real remasterRagdollHash(UnsignedInt id, UnsignedInt salt)
{
	UnsignedInt h = id * 2654435761u + salt * 40503u + 0x9E3779B9u;
	h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
	return (Real)(h & 0xFFFFu) / 65535.0f;
}

static void remasterMatrixToFloats(const Matrix3D& m, float *o)
{
	for (int r = 0; r < 3; ++r)
		for (int c = 0; c < 4; ++c)
			o[r * 4 + c] = m[r][c];
}

static void remasterFloatsToMatrix(const float *o, Matrix3D& m)
{
	for (int r = 0; r < 3; ++r)
		for (int c = 0; c < 4; ++c)
			m[r][c] = o[r * 4 + c];
}

//-------------------------------------------------------------------------------------------------
void W3DModelDraw::remasterRagdollDrop()
{
	W3DRemasterRagdoll *rd = m_remasterRagdoll;
	if (rd == nullptr)
		return;
	m_remasterRagdoll = nullptr;
	if (rd->robj != nullptr)
	{
		if (rd->phase == W3DRemasterRagdoll::LIMP && rd->robj->Class_ID() == RenderObjClass::CLASSID_HLOD)
			static_cast<HLodClass*>(rd->robj)->Remaster_Set_Pose(nullptr, 0);
		REF_PTR_RELEASE(rd->robj);
	}
	if (rd->counted)
		--s_remasterRagdollActive;
	delete rd;
}

//-------------------------------------------------------------------------------------------------
void W3DModelDraw::remasterRagdollUpdate()
{
	if (m_remasterRagdoll == nullptr)
	{
		// start watching only when a live-model infantry drawable starts dying
		if (m_renderObject == nullptr || !getDrawable()->getModelConditionFlags().test(MODELCONDITION_DYING))
			return;
		if (!remasterRagdollsOn())
			return;
		const Object *obj = getDrawable()->getObject();
		if (obj == nullptr || !obj->isKindOf(KINDOF_INFANTRY))
			return;
		m_remasterRagdoll = new W3DRemasterRagdoll;
		W3DRemasterRagdoll *rd = m_remasterRagdoll;
		rd->robj = m_renderObject;
		rd->robj->Add_Ref();
		rd->startMs = WW3D::Get_Logic_Time_Milliseconds();
		rd->lastMs = rd->startMs;
		// which deaths: normal (shot) and exploded only; burned / poisoned / crushed / lasered etc keep their own animation
		DeathType death = DEATH_NORMAL;
		const BodyModuleInterface *body = obj->getBodyModule();
		const DamageInfo *di = body ? body->getLastDamageInfo() : nullptr;
		if (di != nullptr)
			death = di->in.m_deathType;
		const ModelConditionFlags& f = getDrawable()->getModelConditionFlags();
		if ((death != DEATH_NORMAL && death != DEATH_EXPLODED) || f.test(MODELCONDITION_BURNED) || f.test(MODELCONDITION_SPLATTED)
			|| m_renderObject->Class_ID() != RenderObjClass::CLASSID_HLOD || m_renderObject->Get_HTree() == nullptr)
		{
			rd->phase = W3DRemasterRagdoll::OFF;
			return;
		}
		// a corpse first seen when its death animation is already well under way (it died off screen) stays as it is:
		// pushing a body that already lies on the ground would make it jump
		{
			float frame = 0.0f, mult = 1.0f;
			int numFrames = 0, mode = 0;
			if (static_cast<HLodClass*>(m_renderObject)->Peek_Animation_And_Info(frame, numFrames, mode, mult) != nullptr
				&& mode == RenderObjClass::ANIM_MODE_ONCE && numFrames > 4 && frame > 0.45f * (float)numFrames)
			{
				rd->phase = W3DRemasterRagdoll::OFF;
				return;
			}
		}
		rd->delayMs = (death == DEATH_EXPLODED) ? 150.0f : 500.0f + 300.0f * remasterRagdollHash(getDrawable()->getID(), 1);
		rd->boneCount = m_renderObject->Get_HTree()->Num_Pivots();
		if (rd->boneCount < 3 || rd->boneCount > W3DRemasterRagdollSim::MAX_BONES)
			rd->phase = W3DRemasterRagdoll::OFF;
		return;	// first sample next frame
	}

	W3DRemasterRagdoll *rd = m_remasterRagdoll;
	if (rd->phase == W3DRemasterRagdoll::OFF)
		return;
	if (rd->robj != m_renderObject)
	{
		// model swapped under us (should not happen: nukeCurrentRender drops us first) - give up, stock animation
		remasterRagdollDrop();
		m_remasterRagdoll = new W3DRemasterRagdoll;
		m_remasterRagdoll->phase = W3DRemasterRagdoll::OFF;
		return;
	}

	const UnsignedInt now = WW3D::Get_Logic_Time_Milliseconds();
	const Matrix3D& objTm = m_renderObject->Get_Transform();
	const Vector3 objPos = objTm.Get_Translation();
	const int n = rd->boneCount;
	const float groundHere = remasterRagdollGround(nullptr, objPos.X, objPos.Y);
	const Bool airborne = objPos.Z > groundHere + 1.5f;

	if (rd->phase == W3DRemasterRagdoll::WATCH)
	{
		// sample the canned animation's bones (for the start velocity), and wait
		const Real since = (Real)(now - rd->startMs);
		if (airborne)
			rd->wasAirborne = TRUE;
		if (airborne && rd->havePrev && fabsf(objPos.Z - rd->lastObjPos.Z) > 0.05f)
			rd->fell = TRUE;
		W3DRemasterRagdollSim::V3 cur[W3DRemasterRagdollSim::MAX_BONES];
		float mats[W3DRemasterRagdollSim::MAX_BONES][12];
		for (int i = 0; i < n; ++i)
		{
			const Matrix3D& w = m_renderObject->Get_Bone_Transform(i);
			remasterMatrixToFloats(w, mats[i]);
			cur[i].x = mats[i][3]; cur[i].y = mats[i][7]; cur[i].z = mats[i][11];
		}
		// a flung body (the logic throws it for some explosions) keeps its stock flailing until it is down again;
		// a body on a bridge or roof stays up there (floor = the drawable's height)
		Bool ready = since >= rd->delayMs && rd->havePrev;
		// a body in the air (flung by the logic, dropped from a plane / parachute) only goes limp once it is down;
		// one lying still above the terrain (bridge, roof) may go limp there
		if (airborne && (rd->fell || fabsf(objPos.Z - rd->lastObjPos.Z) > 0.05f))
			ready = FALSE;
		if (since > 4000.0f)
			ready = FALSE, rd->phase = W3DRemasterRagdoll::OFF;	// never settled: leave it alone
		if (ready && s_remasterRagdollActive >= REMASTER_RAGDOLL_CAP)
		{
			rd->phase = W3DRemasterRagdoll::OFF;	// too many at once: stock animation
			return;
		}
		if (ready)
		{
			W3DRemasterRagdollSim::V3 vel[W3DRemasterRagdollSim::MAX_BONES];
			int parent[W3DRemasterRagdollSim::MAX_BONES];
			const HTreeClass *tree = m_renderObject->Get_HTree();
			Real dt = (Real)(now - rd->prevSampleMs) * 0.001f;
			if (dt < 0.005f) dt = 0.005f;
			// push from the killing blow (read only): away from the shooter / along the shock wave
			Real pushH = 0.0f, pushUp = 0.0f, dirX = 0.0f, dirY = 0.0f;
			// height weighting of the sideways push: w -> wA * w + wB (the top of the body moves most)
			Real wA = 1.2f, wB = -0.2f;
			const Object *obj = getDrawable()->getObject();
			const BodyModuleInterface *body = obj ? obj->getBodyModule() : nullptr;
			const DamageInfo *di = body ? body->getLastDamageInfo() : nullptr;
			const UnsignedInt id = getDrawable()->getID();
			if (di != nullptr)
			{
				const Coord3D& sw = di->in.m_shockWaveVector;
				Real swLen = sqrtf(sw.x * sw.x + sw.y * sw.y);
				if (swLen > 0.01f)
				{
					dirX = sw.x / swLen; dirY = sw.y / swLen;
				}
				else
				{
					const Object *src = TheGameLogic ? TheGameLogic->findObjectByID(di->in.m_sourceID) : nullptr;
					if (src != nullptr)
					{
						Real dx = objPos.X - src->getPosition()->x, dy = objPos.Y - src->getPosition()->y;
						Real l = sqrtf(dx * dx + dy * dy);
						if (l > 0.01f) { dirX = dx / l; dirY = dy / l; }
					}
				}
				if (dirX == 0.0f && dirY == 0.0f)
				{
					// fall backwards
					Vector3 fwd = objTm.Get_X_Vector();
					Real l = sqrtf(fwd.X * fwd.X + fwd.Y * fwd.Y);
					if (l > 0.01f) { dirX = -fwd.X / l; dirY = -fwd.Y / l; }
				}
				const Real var = 0.75f + 0.5f * remasterRagdollHash(id, 2);
				if (di->in.m_deathType == DEATH_EXPLODED && !rd->wasAirborne)
				{
					Real big = (di->in.m_amount > 400.0f) ? 2.0f : 1.0f;	// superweapons and artillery throw harder
					pushH = 30.0f * var * big;
					pushUp = 28.0f * var * big;
				}
				else if (di->in.m_deathType == DEATH_EXPLODED)
				{
					pushH = 6.0f * var;
				}
				else
				{
					// shot: the top of the body is knocked back and the feet slide forward a little, with a small lift,
					// so the body falls backwards stretched out instead of folding into a heap (offline board variant B)
					pushH = 22.0f * var;
					pushUp = 4.0f;
					wA = 1.6f; wB = -0.5f;
				}
			}
			// bottom / top of the body for the "higher bones get pushed more" weight
			float zMin = 1.0e9f, zMax = -1.0e9f;
			for (int i = 1; i < n; ++i)
			{
				const float ddx = cur[i].x - objPos.X, ddy = cur[i].y - objPos.Y, ddz = cur[i].z - objPos.Z;
				if (ddx * ddx + ddy * ddy + ddz * ddz > W3DRemasterRagdollSim::FAR_BONE * W3DRemasterRagdollSim::FAR_BONE)
					continue;	// parked (hidden) bones are no body part
				if (cur[i].z < zMin) zMin = cur[i].z;
				if (cur[i].z > zMax) zMax = cur[i].z;
			}
			const float hgt = (zMax - zMin > 0.5f) ? (zMax - zMin) : 1.0f;
			for (int i = 0; i < n; ++i)
			{
				parent[i] = (i == 0) ? -1 : tree->Get_Parent_Index(i);
				W3DRemasterRagdollSim::V3 v;
				v.x = (cur[i].x - rd->prevPos[i].x) / dt;
				v.y = (cur[i].y - rd->prevPos[i].y) / dt;
				v.z = (cur[i].z - rd->prevPos[i].z) / dt;
				const float cap = 40.0f;
				float l = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
				if (l > cap) { v.x *= cap / l; v.y *= cap / l; v.z *= cap / l; }
				// higher bones are pushed sideways more, lower ones up more: the body tips over / flips as it flies
				const float w = (cur[i].z - zMin) / hgt;
				v.x += dirX * pushH * (wA * w + wB);
				v.y += dirY * pushH * (wA * w + wB);
				v.z += pushUp * (1.15f - 0.5f * w);
				vel[i] = v;
			}
			if (!rd->sim.init(n, parent, mats, vel))
			{
				rd->phase = W3DRemasterRagdoll::OFF;
				return;
			}
			rd->floorAbove = (objPos.Z > groundHere + 1.0f) ? 1.0f : 0.0f;
			rd->phase = W3DRemasterRagdoll::LIMP;
			rd->counted = TRUE;
			++s_remasterRagdollActive;
			rd->lastMs = now;
			rd->limpStartMs = now;
			rd->accum = 0.0f;
			rd->lastObjPos = objPos;
			++s_remasterRagdollStarted;
			if (s_remasterRagdollStarted == 1 || s_remasterRagdollStarted == 10 || s_remasterRagdollStarted == 100 || s_remasterRagdollStarted == 1000)
			{
				gxLooksLog("Ragdolls: ragdoll #%d: %s, %d bones, death %d, push %.1f up %.1f, %d limp now",
					s_remasterRagdollStarted, getDrawable()->getTemplate()->getName().str(), n, di ? (Int)di->in.m_deathType : -1, pushH, pushUp, s_remasterRagdollActive);
			}
			if (s_remasterRagdollStarted <= 5)
			{
				rd->diag = s_remasterRagdollStarted;
				gxLooksLog("Ragdolls: diag %d start: %s at %.1f,%.1f,%.1f ground %.1f, bone1 %.1f,%.1f,%.1f v %.1f,%.1f,%.1f, airborne %d",
					rd->diag, getDrawable()->getTemplate()->getName().str(), objPos.X, objPos.Y, objPos.Z, groundHere, cur[1].x, cur[1].y, cur[1].z,
					vel[1].x, vel[1].y, vel[1].z, (Int)rd->wasAirborne);
			}
		}
		else
		{
			for (int i = 0; i < n; ++i) rd->prevPos[i] = cur[i];
			rd->prevSampleMs = now;
			rd->havePrev = TRUE;
			rd->lastObjPos = objPos;
			return;
		}
	}

	// LIMP: step the ragdoll (fixed 1/60 s steps), follow the drawable sideways, write the pose
	Real elapsed = (Real)(now - rd->lastMs) * 0.001f;
	rd->lastMs = now;
	if (elapsed > 0.1f) elapsed = 0.1f;
	if (elapsed < 0.0f) elapsed = 0.0f;
	rd->accum += elapsed;
	W3DRemasterRagdollSim::V3 shift;
	shift.x = objPos.X - rd->lastObjPos.X;
	shift.y = objPos.Y - rd->lastObjPos.Y;
	shift.z = 0.0f;
	rd->lastObjPos = objPos;
	// the stock corpse sinks into the ground before the logic removes it: the limp body sinks with it
	if (rd->floorAbove <= 0.0f)
	{
		Real sinkNow = groundHere - objPos.Z;
		if (sinkNow < 0.0f) sinkNow = 0.0f;
		if (sinkNow > rd->sink + 0.001f)
		{
			shift.z = -(sinkNow - rd->sink);
			rd->sink = sinkNow;
		}
	}
	// tether: the body never ends up far from the corpse it draws (a soft pull back beyond 14 units)
	{
		const W3DRemasterRagdollSim::V3 c = rd->sim.center();
		const Real dx = c.x - objPos.X, dy = c.y - objPos.Y;
		const Real d = sqrtf(dx * dx + dy * dy);
		if (d > 14.0f)
		{
			shift.x -= dx * (d - 14.0f) / d;
			shift.y -= dy * (d - 14.0f) / d;
		}
	}
	const float floorZ = (rd->floorAbove > 0.0f) ? objPos.Z : -1.0e9f;
	const float step = 1.0f / 60.0f;
	Int steps = 0;
	if (shift.x != 0.0f || shift.y != 0.0f || shift.z != 0.0f)
		rd->sim.translate(shift);
	const W3DRemasterRagdollSim::V3 noShift = { 0.0f, 0.0f, 0.0f };
	while (rd->accum >= step && steps < 6)
	{
		rd->sim.step(step, REMASTER_RAGDOLL_GRAVITY, remasterRagdollGround, &rd->sink, floorZ, noShift);
		rd->accum -= step;
		++steps;
	}
	if (steps == 6)
		rd->accum = 0.0f;

	float world[W3DRemasterRagdollSim::MAX_BONES][12];
	rd->sim.pose(world);
	// a broken number anywhere: back to the stock animation (never draw garbage)
	for (int i = 1; i < n; ++i)
	{
		for (int k = 0; k < 12; ++k)
		{
			const float x = world[i][k];
			if (!(x == x) || fabsf(x) > 1.0e6f)
			{
				gxLooksLog("Ragdolls: bad number in a pose (%s bone %d), stock animation", getDrawable()->getTemplate()->getName().str(), i);
				static_cast<HLodClass*>(m_renderObject)->Remaster_Set_Pose(nullptr, 0);
				rd->phase = W3DRemasterRagdoll::OFF;
				if (rd->counted) { rd->counted = FALSE; --s_remasterRagdollActive; }
				return;
			}
		}
	}
	// a body that flies apart (or away) is never drawn: back to the stock animation (logged once per game)
	{
		static Int s_gaveUp = 0;
		for (int i = 1; i < n; ++i)
		{
			if (rd->sim.fixed(i))
				continue;	// mover dummies and parked (hidden) bones keep their animated place
			const W3DRemasterRagdollSim::V3& q = rd->sim.position(i);
			const Real dx = q.x - objPos.X, dy = q.y - objPos.Y, dz = q.z - objPos.Z;
			if (dx * dx + dy * dy + dz * dz > 40.0f * 40.0f)
			{
				if (++s_gaveUp <= 3)
					gxLooksLog("Ragdolls: %s bone %d left its corpse (%.0f,%.0f,%.0f from it), stock animation",
						getDrawable()->getTemplate()->getName().str(), i, dx, dy, dz);
				static_cast<HLodClass*>(m_renderObject)->Remaster_Set_Pose(nullptr, 0);
				rd->phase = W3DRemasterRagdoll::OFF;
				if (rd->counted) { rd->counted = FALSE; --s_remasterRagdollActive; }
				return;
			}
		}
	}
	if (rd->diag > 100 && now - rd->limpStartMs > 1500u)
	{
		rd->diag -= 100;
		int hi = 1;
		for (int i = 1; i < n; ++i)
			if (rd->sim.position(i).z > rd->sim.position(hi).z) hi = i;
		const W3DRemasterRagdollSim::V3& p1 = rd->sim.position(hi);
		gxLooksLog("Ragdolls: diag %d after 1.5 s: obj %.1f,%.1f,%.1f ground %.1f, highest particle %.1f,%.1f,%.1f (ground there %.1f), asleep %d",
			rd->diag, objPos.X, objPos.Y, objPos.Z, groundHere, p1.x, p1.y, p1.z, remasterRagdollGround(nullptr, p1.x, p1.y), (Int)rd->sim.asleep());
		rd->diag = 0;
	}
	// inverse of the drawable's transform (rotation * uniform scale + translation), our own: no general inverse needed
	Matrix3D inv(true);
	{
		Real s2 = objTm[0][0] * objTm[0][0] + objTm[1][0] * objTm[1][0] + objTm[2][0] * objTm[2][0];
		if (s2 < 1.0e-8f)
			s2 = 1.0f;
		for (int r = 0; r < 3; ++r)
			for (int c = 0; c < 3; ++c)
				inv[r][c] = objTm[c][r] / s2;
		for (int r = 0; r < 3; ++r)
			inv[r][3] = -(inv[r][0] * objTm[0][3] + inv[r][1] * objTm[1][3] + inv[r][2] * objTm[2][3]);
	}
	Matrix3D pose[W3DRemasterRagdollSim::MAX_BONES];
	pose[0].Make_Identity();
	for (int i = 1; i < n; ++i)
	{
		Matrix3D w;
		remasterFloatsToMatrix(world[i], w);
		Matrix3D::Multiply(inv, w, &pose[i]);
	}
	static_cast<HLodClass*>(m_renderObject)->Remaster_Set_Pose(pose, n);
	if (rd->diag > 0 && rd->diag < 100)
	{
		// once per diag ragdoll: does the drawn hierarchy show exactly the ragdoll? (highest bone at the start)
		int top = 1;
		for (int i = 1; i < n; ++i)
			if (world[i][11] > world[top][11]) top = i;
		const Matrix3D& drawn = m_renderObject->Get_Bone_Transform(top);
		gxLooksLog("Ragdolls: diag %d check: bone %d (%s) ragdoll %.2f,%.2f,%.2f drawn %.2f,%.2f,%.2f, obj %.1f,%.1f,%.1f, x axis %.2f,%.2f,%.2f",
			rd->diag, top, m_renderObject->Get_Bone_Name(top), world[top][3], world[top][7], world[top][11], drawn[0][3], drawn[1][3], drawn[2][3],
			objPos.X, objPos.Y, objPos.Z, drawn[0][0], drawn[1][0], drawn[2][0]);
		rd->diag += 100;	// checked; the after-1.5-s line still comes (diag % 100)
	}
}
