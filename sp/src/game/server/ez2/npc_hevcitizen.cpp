// HEV-equipped resistance fighter. Uses the citizen AI and Mapbase weapon inventory.
#include "cbase.h"
#include "hl2/npc_citizen17.h"
#include "ai_navigator.h"
#include "ai_route.h"
#include "activitylist.h"
#include "items.h"
#include "scripted.h"

#include "tier0/memdbgon.h"

extern ConVar ai_jump_rise;

class CNPC_HEVCitizen : public CNPC_Citizen
{
	DECLARE_CLASS( CNPC_HEVCitizen, CNPC_Citizen );
	DECLARE_DATADESC();

public:
	CNPC_HEVCitizen() : m_bAutoSwitchWeapons( true ), m_iRange( RANGE_MEDIUM ) {}

	void SelectModel() OVERRIDE;
	void Precache() OVERRIDE;
	void NPCInit() OVERRIDE;
	int OnTakeDamage_Alive( const CTakeDamageInfo &info ) OVERRIDE;
	float GetIdealSpeed() const OVERRIDE;
	float GetMaxJumpSpeed() const OVERRIDE;
	bool IsJumpLegal( const Vector &start, const Vector &apex, const Vector &end ) const OVERRIDE;

	// Automatic draws belong to the switch schedule, not PrescheduleThink.
	bool ShouldUnholsterWeapon() OVERRIDE { return false; }
	void OnChangeActiveWeapon( CBaseCombatWeapon *pOldWeapon, CBaseCombatWeapon *pNewWeapon ) OVERRIDE;
	bool GiveBackupWeapon( CBaseCombatWeapon *pWeapon, CBaseEntity *pActivator ) OVERRIDE;

	void GatherConditions() OVERRIDE;
	void BuildScheduleTestBits() OVERRIDE;
	int SelectSchedulePriorityAction() OVERRIDE;
	int SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t failure ) OVERRIDE;
	void StartTask( const Task_t *pTask ) OVERRIDE;
	void RunTask( const Task_t *pTask ) OVERRIDE;
	void PickupItem( CBaseEntity *pItem ) OVERRIDE;

	DEFINE_CUSTOM_AI;

private:
	enum
	{
		COND_HEV_SWITCH_WEAPON = BaseClass::NEXT_CONDITION,
		SCHED_HEV_SWITCH_WEAPON = BaseClass::NEXT_SCHEDULE,
		TASK_HEV_HOLSTER = BaseClass::NEXT_TASK,
		TASK_HEV_DRAW
	};
	enum { RANGE_CLOSE, RANGE_MEDIUM, RANGE_LONG };

	void ProcessAdditionalWeapons( bool bPrecache );
	bool CanChangeEquipment();
	bool ShouldSwitchWeapon();
	int SelectWeaponSlot();
	int WeaponScore( CBaseCombatWeapon *pWeapon, float distance );
	bool IsSeekingMedicine();
	bool CanTakeMedicine( CBaseEntity *pItem );
	CBaseEntity *FindMedicine();

	string_t m_iszAdditionalWeapons;
	string_t m_iszCloseWeapon;
	string_t m_iszLongWeapon;
	bool m_bAutoSwitchWeapons;
	bool m_bLongJump;
	int m_iRange;
	float m_flNextWeaponCheck;
	Activity m_WeaponGesture;
	EHANDLE m_hMedicine;
	float m_flNextMedicineSearch;
	float m_flMedicineTimeout;
};

LINK_ENTITY_TO_CLASS( npc_hevcitizen, CNPC_HEVCitizen );

BEGIN_DATADESC( CNPC_HEVCitizen )
	DEFINE_KEYFIELD( m_iszAdditionalWeapons, FIELD_STRING, "AdditionalWeapons" ),
	DEFINE_KEYFIELD( m_iszCloseWeapon, FIELD_STRING, "CloseRangeWeapon" ),
	DEFINE_KEYFIELD( m_iszLongWeapon, FIELD_STRING, "LongRangeWeapon" ),
	DEFINE_KEYFIELD( m_bAutoSwitchWeapons, FIELD_BOOLEAN, "AutoSwitchWeapons" ),
	DEFINE_KEYFIELD( m_bLongJump, FIELD_BOOLEAN, "HasLongJumpModule" ),
	DEFINE_FIELD( m_iRange, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextWeaponCheck, FIELD_TIME ),
	DEFINE_CUSTOM_FIELD( m_WeaponGesture, ActivityDataOps() ),
	DEFINE_FIELD( m_hMedicine, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextMedicineSearch, FIELD_TIME ),
	DEFINE_FIELD( m_flMedicineTimeout, FIELD_TIME ),
END_DATADESC()

void CNPC_HEVCitizen::SelectModel()
{
	SetCitizenType( CT_UNIQUE );
	if ( GetModelName() == NULL_STRING )
		SetModelName( AllocPooledString( "models/hevsuit_sci.mdl" ) );
}

void CNPC_HEVCitizen::Precache()
{
	BaseClass::Precache();
	ProcessAdditionalWeapons( true );
}

void CNPC_HEVCitizen::NPCInit()
{
	// NPCInit copies the starting health to max health and equips additionalequipment.
	m_iHealth = 150;
	AddEFlags( EFL_NO_DISSOLVE );
	BaseClass::NPCInit();
	if ( CapabilitiesGet() & bits_CAP_USE_WEAPONS )
		ProcessAdditionalWeapons( false );
}

void CNPC_HEVCitizen::ProcessAdditionalWeapons( bool bPrecache )
{
	if ( m_iszAdditionalWeapons == NULL_STRING )
		return;

	CUtlStringList names;
	V_SplitString( STRING( m_iszAdditionalWeapons ), ";", names );
	CUtlVector<string_t> weapons;
	if ( m_spawnEquipment != NULL_STRING && !FStrEq( STRING( m_spawnEquipment ), "0" ) )
		weapons.AddToTail( m_spawnEquipment );

	for ( int i = 0; i < names.Count() && weapons.Count() < MAX_WEAPONS; ++i )
	{
		Q_StripPrecedingAndTrailingWhitespace( names[i] );
		Q_strlower( names[i] );
		if ( Q_strncmp( names[i], "weapon_", 7 ) )
			continue;

		string_t name = AllocPooledString( names[i] );
		if ( weapons.HasElement( name ) )
			continue;

		weapons.AddToTail( name );
		if ( bPrecache )
			UTIL_PrecacheOther( names[i] );
		else if ( !Weapon_OwnsThisType( names[i] ) )
			GiveWeaponHolstered( name );
	}
}

int CNPC_HEVCitizen::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo absorbed = info;
	absorbed.ScaleDamage( 0.2f );
	return BaseClass::OnTakeDamage_Alive( absorbed );
}

float CNPC_HEVCitizen::GetIdealSpeed() const
{
	float speed = BaseClass::GetIdealSpeed();
	if ( m_NPCState == NPC_STATE_COMBAT && !m_hCine && GetNavType() == NAV_GROUND && GetNavigator()->IsGoalActive() )
	{
		Activity movement = GetNavigator()->GetMovementActivity();
		if ( movement == ACT_RUN || movement == ACT_RUN_AIM || movement == ACT_RUN_PROTECTED )
			return speed * 1.3f;
	}

	return speed;
}

float CNPC_HEVCitizen::GetMaxJumpSpeed() const
{
	// The move probe raises the apex when horizontal launch speed is too low.
	return m_bLongJump ? 960.0f : 400.0f;
}

bool CNPC_HEVCitizen::IsJumpLegal( const Vector &start, const Vector &apex, const Vector &end ) const
{
	// Keep the companion rise and map overrides. Distance is a 3D chord, so
	// leave horizontal clearance even at the maximum drop.
	return CNPC_PlayerCompanion::IsJumpLegal( start, apex, end, ai_jump_rise.GetFloat(),
		m_bLongJump ? 576.0f : 224.0f, m_bLongJump ? 640.0f : 256.0f );
}

// A kick may expose another inventory slot, but must never grant a new weapon.
bool CNPC_HEVCitizen::GiveBackupWeapon( CBaseCombatWeapon *pWeapon, CBaseEntity *pActivator )
{
	return SelectWeaponSlot() != -1;
}

bool CNPC_HEVCitizen::CanChangeEquipment()
{
	if ( GetState() != NPC_STATE_COMBAT || !GetEnemy() || IsInAScript() || IsInLockedScene() || m_hCine || IsSurrendered() ||
		 GetNavType() != NAV_GROUND || !GetGroundEntity() || IsWeaponStateChanging() ||
		 ( GetActiveWeapon() && GetActiveWeapon()->m_bInReload ) )
		return false;

	// MoveCalcBaseGoal requests a holster on the ground leg leading to a
	// ladder. Starting a new schedule there would clear the climb path.
	if ( GetNavigator()->IsGoalActive() )
	{
		const AI_Waypoint_t *waypoint = GetNavigator()->GetPath()->GetCurWaypoint();
		const AI_Waypoint_t *next = waypoint ? waypoint->GetNext() : NULL;
		if ( ( waypoint && ( waypoint->NavType() == NAV_CLIMB || waypoint->NavType() == NAV_JUMP ) ) ||
			 ( next && ( next->NavType() == NAV_CLIMB || next->NavType() == NAV_JUMP ) ) )
			return false;
	}

	const Task_t *pTask = GetTask();
	return !IsCurSchedule( SCHED_HIDE_AND_RELOAD, false ) && !IsCurSchedule( SCHED_RELOAD, false ) &&
		( !pTask || pTask->iTask != TASK_RELOAD ) &&
		GetActivity() != ACT_RELOAD && GetActivity() != ACT_RELOAD_LOW &&
		!IsPlayingGesture( TranslateActivity( ACT_GESTURE_RELOAD ) );
}

int CNPC_HEVCitizen::WeaponScore( CBaseCombatWeapon *pWeapon, float distance )
{
	// Check model support without applying the companion squad's pickup quota.
	if ( !pWeapon || pWeapon->IsMarkedForDeletion() || pWeapon->GetOwner() != this ||
		 !Weapon_CanSwitchTo( pWeapon ) || !CBaseCombatCharacter::Weapon_CanUse( pWeapon ) )
		return -1;

	const int caps = pWeapon->CapabilitiesGet();
	if ( !( caps & ( bits_CAP_WEAPON_RANGE_ATTACK1 | bits_CAP_WEAPON_MELEE_ATTACK1 ) ) )
		return -1;

	if ( pWeapon->UsesPrimaryAmmo() )
	{
		if ( pWeapon->UsesClipsForAmmo1() ? pWeapon->Clip1() <= 0 : !pWeapon->HasPrimaryAmmo() )
			return -1;
	}

	// An out-of-range weapon is still a fallback if the NPC must close the gap.
	int score = ( distance >= pWeapon->m_fMinRange1 && distance <= pWeapon->m_fMaxRange1 ) ? 100 : 0;
	string_t preference = m_iRange == RANGE_CLOSE ? m_iszCloseWeapon :
		( m_iRange == RANGE_LONG ? m_iszLongWeapon : NULL_STRING );
	if ( preference != NULL_STRING && FClassnameIs( pWeapon, STRING( preference ) ) )
		return score + 50;

	if ( FClassnameIs( pWeapon, "weapon_crossbow" ) || FClassnameIs( pWeapon, "weapon_sniperrifle" ) )
		return score + ( m_iRange == RANGE_LONG ? 40 : m_iRange == RANGE_MEDIUM ? 25 : 10 );

	switch ( pWeapon->WeaponClassify() )
	{
	case WEPCLASS_SHOTGUN:	return score + ( m_iRange == RANGE_CLOSE ? 40 : 15 );
	case WEPCLASS_RIFLE:	return score + ( m_iRange == RANGE_MEDIUM ? 40 : 30 );
	case WEPCLASS_HANDGUN:	return score + ( m_iRange == RANGE_CLOSE ? 25 : 10 );
	case WEPCLASS_MELEE:	return score + 5;
	default:				return score + 20;
	}
}

int CNPC_HEVCitizen::SelectWeaponSlot()
{
	float distance = GetEnemy() ? GetAbsOrigin().DistTo( GetEnemy()->GetAbsOrigin() ) : 0.0f;
	if ( distance < ( m_iRange == RANGE_CLOSE ? 448.0f : 320.0f ) )
		m_iRange = RANGE_CLOSE;
	else if ( distance > ( m_iRange == RANGE_LONG ? 832.0f : 1024.0f ) )
		m_iRange = RANGE_LONG;
	else
		m_iRange = RANGE_MEDIUM;

	int best = -1;
	int bestScore = -1;
	for ( int i = 0; i < WeaponCount(); ++i )
	{
		CBaseCombatWeapon *pWeapon = GetWeapon( i );
		int score = WeaponScore( pWeapon, distance );
		if ( score < 0 )
			continue;
		if ( pWeapon == GetActiveWeapon() )
			score += 5;

		if ( score > bestScore )
		{
			best = i;
			bestScore = score;
		}
	}
	return best;
}

bool CNPC_HEVCitizen::ShouldSwitchWeapon()
{
	if ( !m_bAutoSwitchWeapons || IsCurSchedule( SCHED_HEV_SWITCH_WEAPON ) ||
		 IsCurSchedule( SCHED_FORCED_GO, false ) || IsCurSchedule( SCHED_FORCED_GO_RUN, false ) ||
		 IsCurSchedule( SCHED_GET_HEALTHKIT ) || IsCurSchedule( SCHED_NEW_WEAPON ) || !CanChangeEquipment() )
		return false;

	// Disarmament bypasses the cooldown. Give an empty active clip its normal
	// reload first: NPCs refill it without drawing on reserve ammo.
	CBaseCombatWeapon *pActive = GetActiveWeapon();
	if ( !pActive && !CanUnholsterWeapon() )
		return false;

	if ( pActive && ( gpGlobals->curtime < m_flNextWeaponCheck ||
		 ( pActive->UsesClipsForAmmo1() && pActive->Clip1() <= 0 ) ) )
		return false;

	int slot = SelectWeaponSlot();
	return slot != -1 && GetWeapon( slot ) != pActive;
}

void CNPC_HEVCitizen::OnChangeActiveWeapon( CBaseCombatWeapon *pOldWeapon, CBaseCombatWeapon *pNewWeapon )
{
	BaseClass::OnChangeActiveWeapon( pOldWeapon, pNewWeapon );
	if ( pNewWeapon )
		m_flNextWeaponCheck = gpGlobals->curtime + 2.0f;
	else if ( pOldWeapon && pOldWeapon->GetOwner() != this && IsWeaponStateChanging() )
	{
		// Disarmed mid-gesture: the animation event can no longer finish the change.
		SetDesiredWeaponState( DESIREDWEAPONSTATE_IGNORE );
	}
}

bool CNPC_HEVCitizen::IsSeekingMedicine()
{
	// Hammer's PickupItem also uses this schedule for non-medical items.
	return IsCurSchedule( SCHED_GET_HEALTHKIT, false ) && GetTarget() == m_hMedicine.Get();
}

bool CNPC_HEVCitizen::CanTakeMedicine( CBaseEntity *pItem )
{
	if ( !pItem || pItem->IsMarkedForDeletion() || pItem->GetOwnerEntity() ||
		 pItem->IsEffectActive( EF_NODRAW ) || pItem->HasSpawnFlags( SF_ITEM_NO_NPC_PICKUP ) ||
		 !( FClassnameIs( pItem, "item_healthkit" ) || FClassnameIs( pItem, "item_healthvial" ) ) )
		return false;

	IPhysicsObject *pPhysics = pItem->VPhysicsGetObject();
	return !( pPhysics && ( pPhysics->GetGameFlags() & FVPHYSICS_PLAYER_HELD ) ) &&
		static_cast<CItem *>( pItem )->GetItemAmount() > 0;
}

CBaseEntity *CNPC_HEVCitizen::FindMedicine()
{
	CBaseEntity *pBest = NULL;
	float nearest = Square( 512.0f );
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512.0f ); sphere.GetCurrentEntity(); sphere.NextEntity() )
	{
		CBaseEntity *pItem = sphere.GetCurrentEntity();
		float dist = GetAbsOrigin().DistToSqr( pItem->GetAbsOrigin() );
		if ( dist < nearest && CanTakeMedicine( pItem ) && !IsUnreachable( pItem ) )
		{
			pBest = pItem;
			nearest = dist;
		}
	}
	return pBest;
}

void CNPC_HEVCitizen::GatherConditions()
{
	BaseClass::GatherConditions();

	ClearCondition( COND_HEV_SWITCH_WEAPON );
	if ( ShouldSwitchWeapon() )
		SetCondition( COND_HEV_SWITCH_WEAPON );

	if ( GetState() != NPC_STATE_COMBAT || IsCurSchedule( SCHED_GET_HEALTHKIT, false ) )
		return;

	ClearCondition( COND_HEALTH_ITEM_AVAILABLE );
	if ( GetHealth() >= GetMaxHealth() || !CanChangeEquipment() )
		return;

	if ( gpGlobals->curtime >= m_flNextMedicineSearch )
	{
		m_flNextMedicineSearch = gpGlobals->curtime + 1.0f;
		m_hMedicine = FindMedicine();
	}
	if ( CanTakeMedicine( m_hMedicine ) )
		SetCondition( COND_HEALTH_ITEM_AVAILABLE );
}

void CNPC_HEVCitizen::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	SetCustomInterruptCondition( COND_HEV_SWITCH_WEAPON );

	if ( IsSeekingMedicine() )
		SetCustomInterruptCondition( COND_HEAR_DANGER );
	else if ( GetState() == NPC_STATE_COMBAT && !IsCurSchedule( SCHED_NEW_WEAPON ) &&
			  !IsCurSchedule( SCHED_TAKE_COVER_FROM_BEST_SOUND ) )
		SetCustomInterruptCondition( COND_HEALTH_ITEM_AVAILABLE );
}

int CNPC_HEVCitizen::SelectSchedulePriorityAction()
{
	if ( HasCondition( COND_HEALTH_ITEM_AVAILABLE ) && GetState() == NPC_STATE_COMBAT )
	{
		ClearCondition( COND_HEALTH_ITEM_AVAILABLE );
		if ( GetHealth() < GetMaxHealth() && CanChangeEquipment() && CanTakeMedicine( m_hMedicine ) )
		{
			SetTarget( m_hMedicine );
			m_flMedicineTimeout = gpGlobals->curtime + 8.0f;
			return SCHED_GET_HEALTHKIT;
		}
	}
	if ( HasCondition( COND_HEV_SWITCH_WEAPON ) )
		return SCHED_HEV_SWITCH_WEAPON;

	return BaseClass::SelectSchedulePriorityAction();
}

int CNPC_HEVCitizen::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t failure )
{
	if ( failedSchedule == SCHED_GET_HEALTHKIT && IsSeekingMedicine() )
	{
		if ( GetTarget() )
			RememberUnreachable( GetTarget(), 10.0f );
		m_hMedicine = NULL;
		m_flNextMedicineSearch = gpGlobals->curtime + 0.5f;
		SetTarget( NULL );
	}
	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, failure );
}

void CNPC_HEVCitizen::StartTask( const Task_t *pTask )
{
	if ( pTask->iTask == TASK_HEV_HOLSTER || pTask->iTask == TASK_HEV_DRAW )
	{
		int layer = -1;
		if ( pTask->iTask == TASK_HEV_HOLSTER )
		{
			if ( GetActiveWeapon() && CanChangeEquipment() )
				layer = HolsterWeapon();
		}
		else if ( !GetActiveWeapon() && CanChangeEquipment() && CanUnholsterWeapon() )
		{
			// A weapon can disappear during the gesture. Resolve the actual
			// slot again instead of queuing ChangeWeapon, which can create it.
			int slot = SelectWeaponSlot();
			if ( slot != -1 )
			{
				m_iLastHolsteredWeapon = slot;
				layer = UnholsterWeapon();
			}
		}

		if ( layer == -1 )
			TaskComplete();
		else
			m_WeaponGesture = GetLayerActivity( layer );
		return;
	}

	if ( IsSeekingMedicine() )
	{
		CBaseEntity *pItem = GetTarget();
		if ( !CanTakeMedicine( pItem ) || GetHealth() >= GetMaxHealth() )
		{
			TaskFail( FAIL_ITEM_NO_FIND );
			return;
		}

		if ( pTask->iTask == TASK_GET_PATH_TO_TARGET_WEAPON )
		{
			// A loose kit on the floor need not sit next to a weapon rack node.
			GetNavigator()->SetGoal( AI_NavGoal_t( pItem->GetAbsOrigin(), ACT_RUN, 24.0f, AIN_DEF_FLAGS, pItem ) );
			return;
		}
		if ( pTask->iTask == TASK_ITEM_PICKUP &&
			 ( GetAbsOrigin().DistToSqr( pItem->GetAbsOrigin() ) > Square( ITEM_PICKUP_TOLERANCE ) || !FVisible( pItem ) ) )
		{
			TaskFail( FAIL_ITEM_NO_FIND );
			return;
		}
	}
	BaseClass::StartTask( pTask );
}

void CNPC_HEVCitizen::RunTask( const Task_t *pTask )
{
	if ( pTask->iTask == TASK_HEV_HOLSTER || pTask->iTask == TASK_HEV_DRAW )
	{
		// The native animation events change the active weapon before the
		// gesture ends. Keep attack and reload tasks out until it finishes.
		if ( !IsPlayingGesture( m_WeaponGesture ) )
			TaskComplete();
		return;
	}

	if ( IsSeekingMedicine() &&
		 ( gpGlobals->curtime >= m_flMedicineTimeout || !CanTakeMedicine( GetTarget() ) || GetHealth() >= GetMaxHealth() ) )
	{
		TaskFail( FAIL_ITEM_NO_FIND );
		return;
	}
	BaseClass::RunTask( pTask );
}

void CNPC_HEVCitizen::PickupItem( CBaseEntity *pItem )
{
	// NPC_EVENT_ITEM_PICKUP fires partway through the pickup animation.
	if ( IsSeekingMedicine() )
	{
		if ( !CanTakeMedicine( pItem ) || GetHealth() >= GetMaxHealth() )
			return;
		m_hMedicine = NULL;
	}
	BaseClass::PickupItem( pItem );
}

AI_BEGIN_CUSTOM_NPC( npc_hevcitizen, CNPC_HEVCitizen )
	DECLARE_CONDITION( COND_HEV_SWITCH_WEAPON )
	DECLARE_TASK( TASK_HEV_HOLSTER )
	DECLARE_TASK( TASK_HEV_DRAW )

	DEFINE_SCHEDULE
	(
		SCHED_HEV_SWITCH_WEAPON,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_IDLE"
		"		TASK_HEV_HOLSTER		0"
		"		TASK_HEV_DRAW			0"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)
AI_END_CUSTOM_NPC()
