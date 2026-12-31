// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"

#pragma region GameplayCue
LB_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_GameplayCue_Dash);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_GameplayCue_HitStop);	// 히트스톱 (서버가 피격 대상 ASC에서 Execute → 클라에서 ULB_GCN_HitStop)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_GameplayCue_HitSound);	// 타격음 (서버가 피격 대상 ASC에서 Execute → 각 클라에서 ULB_GCN_HitSound)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_GameplayCue_Monster_Stomp_Telegraph);	// 착지 충격파 예고 범위 (Location = 지면 중심, RawMagnitude = 반경). ULB_GA_MonsterStomp가 Add/Remove
#pragma endregion

#pragma region CameraShake
// 카메라 쉐이크 (ULB_DA_CameraShake Presets 키)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CameraShake);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CameraShake_Dodge);		// 대쉬
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CameraShake_Hit);		// 피격
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CameraShake_HeavyHit);	// 강피격 / 평타 막타
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CameraShake_Skill);		// 스킬
#pragma endregion

#pragma region Sound
// 사운드 (SoundData DT 행 이름). 세부 태그는 부모 행으로 폴백: Sound.SFX.Hit.Sword → Sound.SFX.Hit → Sound.SFX
// 캐릭터·몬스터별로 나누고 싶으면 에디터 Project Settings > GameplayTags에서 하위 태그만 추가 (예: Sound.Character.Attack.Knight)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound);
// BGM (PlayBGM. 맵 자동 BGM은 태그 없이 DT 행 이름 Sound.BGM.Map.<맵 이름>)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_BGM);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_BGM_Town);		// 마을
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_BGM_Dungeon);	// 던전 일반 방
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_BGM_Boss);		// 보스방
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_BGM_Test);		// 테스트 맵
// 효과음 (무기·스킬·오브젝트)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Swing);			// 휘두르기 (ULB_AN_PlaySound)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Swing_Knife);		// 단검 휘두르기
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Swing_Sword);		// 검 휘두르기
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Swing_Bow);			// 활 시위·발사
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Hit);				// 타격음 기본 (FLB_DamageType::HitSoundTag가 비었을 때)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Hit_Knife);			// 단검 타격음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Hit_Sword);			// 검 타격음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Hit_Bow);			// 화살 명중음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Hit_Slash_00);			// 검기(Slash) 명중 00
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Cast);		// 스킬 시전
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Projectile);	// 투사체 발사
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Impact);		// 스킬·투사체 명중/폭발
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Dash);		// 대쉬(스텝) 효과음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Dodge);		// 회피(구르기) 효과음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Skill_Jump);		// 점프 효과음 (발구름·바람)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Projectile_Slash_00);	// 검기(Slash) 발사 00
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Object);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Object_Break);		// 항아리 등 파괴
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Object_ItemDrop);	// 아이템 드롭
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_SFX_Footstep);			// 발소리 (걷기/달리기 애니에 LB_AN_PlaySound)
// 몬스터
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster_Attack);	// 공격 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster_Hit);		// 몬스터 공격이 명중했을 때 타격음 (몬스터 공격 FLB_DamageType::HitSoundTag)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster_Hurt);		// 피격 신음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster_Death);	// 사망
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Monster_Roar);		// 등장·포효
// 플레이어 캐릭터 보이스
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Attack);	// 공격 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Skill);	// 필살기 외침
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Hurt);	// 피격 신음
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Death);	// 사망
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Dodge);	// 대쉬·점프 짧은 기합
// 캐릭터 타입별 보이스 (캐릭터마다 몽타주가 따로라서 LB_AN_PlaySound에 전체 태그 지정. 행이 없으면 VoiceNN → Sound.Character로 폴백)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Attack);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Attack_Normal);	// 약공격(Z) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Attack_Strong);	// 강공격(X) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Hurt);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Dodge);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Damaged);	// 캐릭터 00 피격 (데미지 받음)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice00_Jump);		// 캐릭터 00 점프 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Attack);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Attack_Normal);	// 약공격(Z) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Attack_Strong);	// 강공격(X) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Hurt);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Dodge);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Damaged);	// 캐릭터 01 피격 (데미지 받음)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice01_Jump);		// 캐릭터 01 점프 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Attack);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Attack_Normal);	// 약공격(Z) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Attack_Strong);	// 강공격(X) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Hurt);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Dodge);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Damaged);	// 캐릭터 02 피격 (데미지 받음)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice02_Jump);		// 캐릭터 02 점프 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Attack);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Attack_Normal);	// 약공격(Z) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Attack_Strong);	// 강공격(X) 기합
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Hurt);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Dodge);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Damaged);	// 캐릭터 03 피격 (데미지 받음)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_Character_Voice03_Jump);		// 캐릭터 03 점프 기합
// UI
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Click);		// 버튼 클릭
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Open);		// 창 열기
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Close);		// 창 닫기
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Equip);		// 장착
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_ItemGet);	// 아이템 획득
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Hover);	// 버튼 호버(마우스 올림)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Cancel);	// 취소 버튼
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Confirm);	// 확인/결정 버튼
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Error);	// 불가 알림(골드 부족·쿨타임 등)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Tab);	// 탭 전환
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Drag);	// 슬롯 아이콘 집기(드래그 시작)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Drop);	// 슬롯에 내려놓기(퀵슬롯 등록 등)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Unequip);	// 장착 해제
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_ItemUse);	// 아이템 사용(포션 등)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Potion);	// 소비템 사용 (ULB_DA_ConsumableInfo::UseSound 기본값)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_ItemBuy);	// 아이템 구매
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_ItemSell);	// 아이템 판매
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_Notify);	// 알림 팝업
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_LevelUp);	// 레벨업
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_MissionClear);	// 미션 클리어 징글 (2D, 맵 BGM은 필요하면 따로 멈춤)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Sound_UI_MissionOver);	// 미션 실패 징글 (2D, 맵 BGM은 필요하면 따로 멈춤)
#pragma endregion

#pragma region Team
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Team);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Team_Player);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Team_Monster);
#pragma endregion

#pragma region Attack
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATK_Normal);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATK_Strong);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATK_Ultimate);

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATKType);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATKType_Normal);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ATKType_Crit);
#pragma endregion

#pragma region SetByCaller
// SetByCaller 키
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Data_Damage);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Data_DamageMultiplier);	// 피해 배율 SetByCaller (ULB_ExecCalc_Damage가 읽음)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Data_HitReact);			// 피격 세기 SetByCaller (ELB_HitReactType 값, AttributeSet이 읽음)
#pragma endregion

#pragma region Cooldown
// 스킬 쿨타임 부모 태그. 스킬별 하위 태그(Cooldown.Skill.4100 등)는 에디터 GameplayTags에서 추가
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Cooldown_Skill);
// 몬스터 전용 스킬 쿨타임 부모. 각 스킬 쿨타임 GE는 이 하위의 고유 태그를 GrantedTags로 부여
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Cooldown_Monster);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Cooldown_Monster_ShieldCounter);	// SkeletonGuardian 방패 반격
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Cooldown_Monster_CryptGuardStomp);	// CryptGuardZombie 착지 충격파
#pragma endregion

#pragma region Input
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Input);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Input_Normal);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Input_Strong);
#pragma endregion

#pragma region DamageType
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_DMGType);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_DMGType_Normal);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_DMGType_Fire);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_DMGType_Ice);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_DMGType_Lightning);
#pragma endregion


#pragma region Ability
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Combo);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_HitReact);	// 피격 (ULB_GA_HitReact)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Sprint);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Dodge);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Jump);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Skill);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Ultimate);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_BuildTower);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Tower_ATK);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_InterAction);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Monster_Attack_Melee);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Monster_Attack_Skill);	// 몬스터 전용 스킬 분류 (기본공격 정확 일치 조회에서 제외)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Revive);		// 부활 (ULB_GA_Revive, 쓰러진 본인)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_ReviveAssist);	// 부활 돕기 (ULB_GA_ReviveAssist, 살아있는 아군)
#pragma endregion

#pragma region State
//캐릭터상태

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State);

// [행동 상태] GA의 ActivationOwnedTags로만 부여 (Loose 태그로 직접 Add/Remove 금지)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action_Attacking);	// 평타 (Z/X)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action_Skill);		// 스킬
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action_Dodge);		// 대쉬
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action_Sprint);	// 스프린트
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Action_Revive);	// 쓰러진 아군 부활 돕는 중

// [입력 차단] GA가 아닌 동작(이동/점프/회전)을 코드에서 체크할 때 사용
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Block);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Block_Move);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Block_Jump);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Block_Rotate);

// [외부 상태]
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Hit);			// 피격
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Movement_InAir);	// 공중 (OnMovementModeChanged에서 부여/제거)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Invincible);	//무적
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Monster_Guarding);	// 몬스터 방패 방어 자세 (전용 스킬 GA가 부여)

// ---- DEPRECATED: 아래 사용처(NormalAttack/Sprint/BattleComponent/PlayerState) 교체 후 삭제 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Idle);					// → State.Action 없음으로 판단
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_ATK);					// → State.Action.Attacking
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Run);					// → State.Action.Sprint
#pragma endregion


#pragma region Event
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Revive);	// 부활 게이지 완료 → ULB_GA_Revive (ULB_ReviveComponent가 서버에서 보냄)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Hit);		// 살아있는 대상이 피해를 받음 → ULB_GA_HitReact (AttributeSet이 보냄)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Hit_Light);	// 약피격 (Hit_01~03)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Hit_Heavy);	// 강피격, 날아감 (KnockBack)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Start);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_End);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Projectile_Spawn);	// LB Spawn Projectile 노티파이 → GA가 투사체 스폰 (Payload.OptionalObject = 노티파이)
// 몬스터 StateTree 이벤트: 플레이어 Pawn이 새로 Possess되어 탐색 대상이 생김
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_AI_PlayerAvailable);
#pragma endregion

#pragma region Weapon
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Weapon);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Weapon_Dual);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Weapon_Dual_Left);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Weapon_Dual_Right);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Weapon_Twohanded);
#pragma endregion

#pragma region CharacterClass
// 캐릭터 유형 (캐릭터 생성 화면·세이브 슬롯에서 사용)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Class);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Class_Rogue);	// 단검 도적
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Class_Archer);	// 아처
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Class_Katana);	// 카타나
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Class_Mage);		// 마법사
#pragma endregion

#pragma region Item
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Equip);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Consumable);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Currency);

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Grade);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Grade_Tier1); 
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Grade_Tier2);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Grade_Tier3);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Item_Grade_Tier4);
#pragma endregion


#pragma region Equip
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Weapon);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor_Head);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor_Top);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor_Bottom);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor_Hands);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Armor_Feet);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Equip_Accessory);
#pragma endregion

#pragma region Combo
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_None);

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L1);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L2);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L3);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L4);

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L1R1);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L1R2);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L1R3);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L1R4);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L2R1);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L2R2);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Left_L3R1);

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Right_R1);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Right_R2);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combo_Right_R3);
#pragma endregion
