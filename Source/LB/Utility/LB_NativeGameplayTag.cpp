// Fill out your copyright notice in the Description page of Project Settings.


#include "Utility/LB_NativeGameplayTag.h"

#pragma region GameplayCue
UE_DEFINE_GAMEPLAY_TAG(TAG_GameplayCue_Dash, "GameplayCue.Dash");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_HitStop, "GameplayCue.HitStop", "히트스톱 (명중 순간 애니 일시 감속)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_HitSound, "GameplayCue.HitSound", "타격음 (명중 지점에서 재생)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_Monster_Stomp_Telegraph, "GameplayCue.Monster.Stomp.Telegraph", "착지 충격파 예고 범위 (Location = 중심, RawMagnitude = 반경)");
#pragma endregion

#pragma region CameraShake
UE_DEFINE_GAMEPLAY_TAG(TAG_CameraShake, "CameraShake");
UE_DEFINE_GAMEPLAY_TAG(TAG_CameraShake_Dodge, "CameraShake.Dodge");
UE_DEFINE_GAMEPLAY_TAG(TAG_CameraShake_Hit, "CameraShake.Hit");
UE_DEFINE_GAMEPLAY_TAG(TAG_CameraShake_HeavyHit, "CameraShake.HeavyHit");
UE_DEFINE_GAMEPLAY_TAG(TAG_CameraShake_Skill, "CameraShake.Skill");
#pragma endregion

#pragma region Sound
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound, "Sound", "사운드 (SoundData DT 행 이름)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_BGM, "Sound.BGM", "BGM");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_BGM_Town, "Sound.BGM.Town", "마을 BGM");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_BGM_Dungeon, "Sound.BGM.Dungeon", "던전 BGM");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_BGM_Boss, "Sound.BGM.Boss", "보스방 BGM");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_BGM_Test, "Sound.BGM.Test", "테스트 맵 BGM");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX, "Sound.SFX", "효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Swing, "Sound.SFX.Swing", "휘두르기");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Swing_Knife, "Sound.SFX.Swing.Knife", "단검 휘두르기");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Swing_Sword, "Sound.SFX.Swing.Sword", "검 휘두르기");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Swing_Bow, "Sound.SFX.Swing.Bow", "활 시위·발사");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Hit, "Sound.SFX.Hit", "타격음 기본");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Hit_Knife, "Sound.SFX.Hit.Knife", "단검 타격음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Hit_Sword, "Sound.SFX.Hit.Sword", "검 타격음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Hit_Bow, "Sound.SFX.Hit.Bow", "화살 명중음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Hit_Slash_00, "Sound.SFX.Hit.Slash.00", "검기 명중 00");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill, "Sound.SFX.Skill", "스킬 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Cast, "Sound.SFX.Skill.Cast", "스킬 시전");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Projectile, "Sound.SFX.Skill.Projectile", "투사체 발사");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Impact, "Sound.SFX.Skill.Impact", "스킬·투사체 명중/폭발");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Dash, "Sound.SFX.Skill.Dash", "대쉬(스텝) 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Dodge, "Sound.SFX.Skill.Dodge", "회피(구르기) 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Skill_Jump, "Sound.SFX.Skill.Jump", "점프 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Projectile_Slash_00, "Sound.SFX.Projectile.Slash.00", "검기 발사 00");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Object, "Sound.SFX.Object", "오브젝트 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Object_Break, "Sound.SFX.Object.Break", "파괴");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Object_ItemDrop, "Sound.SFX.Object.ItemDrop", "아이템 드롭");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_SFX_Footstep, "Sound.SFX.Footstep", "발소리");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster, "Sound.Monster", "몬스터");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster_Attack, "Sound.Monster.Attack", "몬스터 공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster_Hit, "Sound.Monster.Hit", "몬스터 공격 타격음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster_Hurt, "Sound.Monster.Hurt", "몬스터 피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster_Death, "Sound.Monster.Death", "몬스터 사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Monster_Roar, "Sound.Monster.Roar", "몬스터 등장·포효");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character, "Sound.Character", "플레이어 캐릭터 보이스");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Attack, "Sound.Character.Attack", "공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Skill, "Sound.Character.Skill", "필살기 외침");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Hurt, "Sound.Character.Hurt", "피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Death, "Sound.Character.Death", "사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Dodge, "Sound.Character.Dodge", "대쉬·점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00, "Sound.Character.Voice00", "캐릭터 타입 00 보이스");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Attack, "Sound.Character.Voice00.Attack", "캐릭터 00 공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Attack_Normal, "Sound.Character.Voice00.Attack.Normal", "캐릭터 00 약공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Attack_Strong, "Sound.Character.Voice00.Attack.Strong", "캐릭터 00 강공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Skill, "Sound.Character.Voice00.Skill", "캐릭터 00 필살기 외침");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Hurt, "Sound.Character.Voice00.Hurt", "캐릭터 00 피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Death, "Sound.Character.Voice00.Death", "캐릭터 00 사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Dodge, "Sound.Character.Voice00.Dodge", "캐릭터 00 대쉬·점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Damaged, "Sound.Character.Voice00.Damaged", "캐릭터 00 피격");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice00_Jump, "Sound.Character.Voice00.Jump", "캐릭터 00 점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01, "Sound.Character.Voice01", "캐릭터 타입 01 보이스");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Attack, "Sound.Character.Voice01.Attack", "캐릭터 01 공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Attack_Normal, "Sound.Character.Voice01.Attack.Normal", "캐릭터 01 약공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Attack_Strong, "Sound.Character.Voice01.Attack.Strong", "캐릭터 01 강공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Skill, "Sound.Character.Voice01.Skill", "캐릭터 01 필살기 외침");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Hurt, "Sound.Character.Voice01.Hurt", "캐릭터 01 피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Death, "Sound.Character.Voice01.Death", "캐릭터 01 사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Dodge, "Sound.Character.Voice01.Dodge", "캐릭터 01 대쉬·점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Damaged, "Sound.Character.Voice01.Damaged", "캐릭터 01 피격");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice01_Jump, "Sound.Character.Voice01.Jump", "캐릭터 01 점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02, "Sound.Character.Voice02", "캐릭터 타입 02 보이스");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Attack, "Sound.Character.Voice02.Attack", "캐릭터 02 공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Attack_Normal, "Sound.Character.Voice02.Attack.Normal", "캐릭터 02 약공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Attack_Strong, "Sound.Character.Voice02.Attack.Strong", "캐릭터 02 강공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Skill, "Sound.Character.Voice02.Skill", "캐릭터 02 필살기 외침");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Hurt, "Sound.Character.Voice02.Hurt", "캐릭터 02 피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Death, "Sound.Character.Voice02.Death", "캐릭터 02 사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Dodge, "Sound.Character.Voice02.Dodge", "캐릭터 02 대쉬·점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Damaged, "Sound.Character.Voice02.Damaged", "캐릭터 02 피격");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice02_Jump, "Sound.Character.Voice02.Jump", "캐릭터 02 점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03, "Sound.Character.Voice03", "캐릭터 타입 03 보이스");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Attack, "Sound.Character.Voice03.Attack", "캐릭터 03 공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Attack_Normal, "Sound.Character.Voice03.Attack.Normal", "캐릭터 03 약공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Attack_Strong, "Sound.Character.Voice03.Attack.Strong", "캐릭터 03 강공격 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Skill, "Sound.Character.Voice03.Skill", "캐릭터 03 필살기 외침");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Hurt, "Sound.Character.Voice03.Hurt", "캐릭터 03 피격 신음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Death, "Sound.Character.Voice03.Death", "캐릭터 03 사망");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Dodge, "Sound.Character.Voice03.Dodge", "캐릭터 03 대쉬·점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Damaged, "Sound.Character.Voice03.Damaged", "캐릭터 03 피격");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_Character_Voice03_Jump, "Sound.Character.Voice03.Jump", "캐릭터 03 점프 기합");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI, "Sound.UI", "UI 효과음");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Click, "Sound.UI.Click", "버튼 클릭");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Open, "Sound.UI.Open", "창 열기");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Close, "Sound.UI.Close", "창 닫기");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Equip, "Sound.UI.Equip", "장착");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_ItemGet, "Sound.UI.ItemGet", "아이템 획득");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Hover, "Sound.UI.Hover", "버튼 호버(마우스 올림)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Cancel, "Sound.UI.Cancel", "취소 버튼");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Confirm, "Sound.UI.Confirm", "확인/결정 버튼");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Error, "Sound.UI.Error", "불가 알림(골드 부족·쿨타임 등)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Tab, "Sound.UI.Tab", "탭 전환");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Drag, "Sound.UI.Drag", "슬롯 아이콘 집기(드래그 시작)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Drop, "Sound.UI.Drop", "슬롯에 내려놓기(퀵슬롯 등록 등)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Unequip, "Sound.UI.Unequip", "장착 해제");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_ItemUse, "Sound.UI.ItemUse", "아이템 사용(포션 등)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Potion, "Sound.UI.Potion", "소비템 사용");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_ItemBuy, "Sound.UI.ItemBuy", "아이템 구매");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_ItemSell, "Sound.UI.ItemSell", "아이템 판매");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_Notify, "Sound.UI.Notify", "알림 팝업");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_LevelUp, "Sound.UI.LevelUp", "레벨업");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_MissionClear, "Sound.UI.MissionClear", "미션 클리어 징글");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Sound_UI_MissionOver, "Sound.UI.MissionOver", "미션 실패 징글");
#pragma endregion

#pragma region Team
UE_DEFINE_GAMEPLAY_TAG(TAG_Team, "Team");
UE_DEFINE_GAMEPLAY_TAG(TAG_Team_Player, "Team.Player");
UE_DEFINE_GAMEPLAY_TAG(TAG_Team_Monster, "Team.Monster");
#pragma endregion

#pragma region Attack
UE_DEFINE_GAMEPLAY_TAG(TAG_ATK_Normal, "ATK.Normal");
UE_DEFINE_GAMEPLAY_TAG(TAG_ATK_Strong, "ATK.Strong");
UE_DEFINE_GAMEPLAY_TAG(TAG_ATK_Ultimate, "ATK.Ultimate");

UE_DEFINE_GAMEPLAY_TAG(TAG_ATKType, "ATKType");
UE_DEFINE_GAMEPLAY_TAG(TAG_ATKType_Normal, "ATKType.Normal");
UE_DEFINE_GAMEPLAY_TAG(TAG_ATKType_Crit, "ATKType.Crit");
#pragma endregion

#pragma region SetByCaller
UE_DEFINE_GAMEPLAY_TAG(TAG_Data_Damage, "Data.Damage");
UE_DEFINE_GAMEPLAY_TAG(TAG_Data_DamageMultiplier, "Data.DamageMultiplier");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Data_HitReact, "Data.HitReact", "피격 세기 (0 없음 / 1 약 / 2 강)");
#pragma endregion

#pragma region Cooldown
// 스킬 쿨타임 부모 태그
UE_DEFINE_GAMEPLAY_TAG(TAG_Cooldown_Skill, "Cooldown.Skill");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_Monster, "Cooldown.Monster", "몬스터 전용 스킬 쿨타임 부모");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_Monster_ShieldCounter, "Cooldown.Monster.ShieldCounter", "SkeletonGuardian 방패 반격 쿨타임");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_Monster_CryptGuardStomp, "Cooldown.Monster.CryptGuardStomp", "CryptGuardZombie 착지 충격파 쿨타임");
#pragma endregion

#pragma region Input
UE_DEFINE_GAMEPLAY_TAG(TAG_Input, "Input");
UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Normal, "Input.Normal");
UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Strong, "Input.Strong");
#pragma endregion

#pragma region DamageType
UE_DEFINE_GAMEPLAY_TAG(TAG_DMGType, "DMGType");
UE_DEFINE_GAMEPLAY_TAG(TAG_DMGType_Normal, "DMGType.Normal");
UE_DEFINE_GAMEPLAY_TAG(TAG_DMGType_Fire, "DMGType.Fire");
UE_DEFINE_GAMEPLAY_TAG(TAG_DMGType_Ice, "DMGType.Ice");
UE_DEFINE_GAMEPLAY_TAG(TAG_DMGType_Lightning, "DMGType.Lightning");
#pragma endregion

#pragma region Ability
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability, "Ability");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Death, "Ability.Death");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_HitReact, "Ability.HitReact", "피격 리액션");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Combo, "Ability.Combo");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Sprint, "Ability.Sprint");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Dodge, "Ability.Dodge");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Jump, "Ability.Jump");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Skill, "Ability.Skill");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Ultimate, "Ability.Ultimate");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_BuildTower, "Ability.BuildTower");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Tower_ATK, "Ability.Tower.ATK");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_InterAction, "Ability.InterAction");
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Monster_Attack_Melee, "Ability.Monster.Attack.Melee");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_Monster_Attack_Skill, "Ability.Monster.Attack.Skill", "몬스터 전용 스킬 (ULB_GA_MonsterAttackSkill)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_Revive, "Ability.Revive", "부활 (쓰러진 본인)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_ReviveAssist, "Ability.ReviveAssist", "쓰러진 아군 부활 돕기");
#pragma endregion

#pragma region State
UE_DEFINE_GAMEPLAY_TAG(TAG_State, "State");

UE_DEFINE_GAMEPLAY_TAG(TAG_State_Action, "State.Action");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Action_Attacking, "State.Action.Attacking", "평타(Z/X) 중");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Action_Skill, "State.Action.Skill", "스킬 사용 중");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Action_Dodge, "State.Action.Dodge", "대쉬 중");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Action_Sprint, "State.Action.Sprint", "스프린트 중");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Action_Revive, "State.Action.Revive", "쓰러진 아군 부활 돕는 중");

UE_DEFINE_GAMEPLAY_TAG(TAG_State_Block, "State.Block");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Block_Move, "State.Block.Move", "이동 입력 차단");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Block_Jump, "State.Block.Jump", "점프 차단");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Block_Rotate, "State.Block.Rotate", "방향 전환 차단");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Hit, "State.Hit", "피격(경직) 중");
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Death, "State.Death");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Movement_InAir, "State.Movement.InAir", "공중 상태 (낙하/점프/공중 콤보)");
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Invincible, "State.Invincible");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Monster_Guarding, "State.Monster.Guarding", "몬스터 방패 방어 자세 중");

// ---- DEPRECATED: 아래 사용처(NormalAttack/Sprint/BattleComponent/PlayerState) 교체 후 삭제 ----
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Idle, "State.Idle");
UE_DEFINE_GAMEPLAY_TAG(TAG_State_ATK, "State.ATK");
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Run, "State.Run");
#pragma endregion


#pragma region Event
UE_DEFINE_GAMEPLAY_TAG(TAG_Event, "Event");
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Start, "Event.Start");
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Death,   "Event.Death");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Revive, "Event.Revive", "부활 게이지 완료 → 부활 GA");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Hit, "Event.Hit", "피격 (살아있는 대상이 피해를 받음)");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Hit_Light, "Event.Hit.Light", "약피격");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Hit_Heavy, "Event.Hit.Heavy", "강피격 (날아감)");
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_End,   "Event.End");
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Projectile_Spawn, "Event.Projectile.Spawn");
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_AI_PlayerAvailable, "Event.AI.PlayerAvailable");
#pragma endregion

#pragma region Weapon
UE_DEFINE_GAMEPLAY_TAG(TAG_Weapon			, "Weapon");
UE_DEFINE_GAMEPLAY_TAG(TAG_Weapon_Dual		, "Weapon.Dual");
UE_DEFINE_GAMEPLAY_TAG(TAG_Weapon_Dual_Left		, "Weapon.Dual.Left");
UE_DEFINE_GAMEPLAY_TAG(TAG_Weapon_Dual_Right		, "Weapon.Dual.Right");
UE_DEFINE_GAMEPLAY_TAG(TAG_Weapon_Twohanded , "Weapon.Twohanded");
#pragma endregion

#pragma region CharacterClass
UE_DEFINE_GAMEPLAY_TAG(TAG_Class			, "Class");
UE_DEFINE_GAMEPLAY_TAG(TAG_Class_Rogue		, "Class.Rogue");
UE_DEFINE_GAMEPLAY_TAG(TAG_Class_Archer	, "Class.Archer");
UE_DEFINE_GAMEPLAY_TAG(TAG_Class_Katana	, "Class.Katana");
UE_DEFINE_GAMEPLAY_TAG(TAG_Class_Mage		, "Class.Mage");
#pragma endregion


#pragma region Item
UE_DEFINE_GAMEPLAY_TAG(TAG_Item					, "Item");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Equip			, "Item.Equip");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Consumable		, "Item.Consumable");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Currency		, "Item.Currency");

UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Grade			, "Item.Grade");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Grade_Tier1		, "Item.Grade.Tier1");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Grade_Tier2		, "Item.Grade.Tier2");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Grade_Tier3		, "Item.Grade.Tier3");
UE_DEFINE_GAMEPLAY_TAG(TAG_Item_Grade_Tier4     , "Item.Grade.Tier4");
#pragma endregion


#pragma region Equip
UE_DEFINE_GAMEPLAY_TAG(TAG_Equip			, "Equip");
UE_DEFINE_GAMEPLAY_TAG(TAG_Equip_Weapon		, "Equip.Weapon");
UE_DEFINE_GAMEPLAY_TAG(TAG_Equip_Armor		, "Equip.Armor");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Armor_Head,  "Equip.Armor.Head",  "장비 슬롯: 머리");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Armor_Top,  "Equip.Armor.Top",  "장비 슬롯: 상의");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Armor_Bottom,  "Equip.Armor.Bottom",  "장비 슬롯: 하의");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Armor_Hands, "Equip.Armor.Hands", "장비 슬롯: 장갑");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Armor_Feet,  "Equip.Armor.Feet",  "장비 슬롯: 신발");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Equip_Accessory,   "Equip.Accessory",   "장비 슬롯: 악세사리 (최대 4칸)");
#pragma endregion

#pragma region Combo
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_None, "Combo.None");

UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L1, "Combo.Left.L1");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L2, "Combo.Left.L2");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L3, "Combo.Left.L3");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L4, "Combo.Left.L4");

UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L1R1, "Combo.Left.L1R1");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L1R2, "Combo.Left.L1R2");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L1R3, "Combo.Left.L1R3");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L1R4, "Combo.Left.L1R4");

UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L2R1, "Combo.Left.L2R1");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L2R2, "Combo.Left.L2R2");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Left_L3R1, "Combo.Left.L3R1");

UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Right_R1, "Combo.Right.R1");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Right_R2, "Combo.Right.R2");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combo_Right_R3, "Combo.Right.R3");
#pragma endregion
