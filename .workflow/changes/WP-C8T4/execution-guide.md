# WP-C8T4 타락한 경비병 충격파 구르기

[WP-G5R2](../WP-G5R2/execution-guide.md)의 전체 PIE와 PR 머지 후 최신 master에서 시작한다. 전용 스킬 선택, `ULB_GA_MonsterAttackSkill` 및 엘리트 원본 에셋 연결을 확인한다. [선행 관계](../../planned/README.md)와 [엘리트 스킬 설계](../../../../LB-wiki/combat/stage01-elite-monster-skills.md).

## 실행 순서

1. CT-001에서 스킬 수명과 서버의 예고·착지 판정을 완성한다. CT-002에서 Montage 이벤트를 연결하고 E01에서 사람이 Cue, Montage, BP와 Data Asset을 작업한다.
2. E02는 기존 `Elite_Lead`를 PIE 세션에서만 교체해 수행한다. 정상 방 진입으로 스폰한 개체를 사용하고 레벨에 두 엘리트를 함께 배치하지 않는다. 에셋을 저장하면 에디터를 닫고 최종 Diff 기준으로 빌드한다.

서버 위치와 반경, 예고·착지 시각, 두 플레이어의 범위 안팎과 피해 횟수, 중단 뒤 Cue 제거 여부를 기록한다. Timeout은 예고 후 서버 Montage를 일시 정지해 유도하고, 첫 정상 착지 때는 근접 공격과 화면 표시를 양쪽에서 확인한다.
