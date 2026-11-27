# WP-N4L7 실행 가이드

기준은 던전 방 상태가 반영된 `d28f941`과 기존 항아리 Loot 구현이다. 대상 브랜치는 `feature/monster-lifecycle`이다. 시작 전에 사용 중인 체크아웃에 `OnMonsterDefeated`, 방 재방문 복구, `RollLoot()`가 있는지 확인한다.

1. CT-001을 실행하고 E01에서 공용 Template과 Swarm01을 연결한다. 기존 `ABP_MeleeMonster`를 템플릿 기반 자식으로 연결할 수 있는지 먼저 확인한다. 새 자식이 필요하면 `BP_MeleeMonster` Mesh의 Anim Class를 변경하고 기존 에셋을 참조하는 다른 경로는 검토 후 유지한다.
2. CT-002를 실행하고 E02에서 비루프 사망 시퀀스와 서버 제거 시간을 맞춘다. 기존 공격 Slot 이름과 전투 Notify는 E01에 이어 확인한다.
3. CT-003을 실행한 뒤 E99에서 확정 드롭 설정으로 통합 검증한다. 양쪽에서 아이템이 실제 생성되는지 확인할 때는 플레이어가 Spawn 위치와 겹쳐 즉시 줍지 않도록 위치를 조정한다.

C++ CT 후 에디터를 닫은 상태에서 일반 빌드를 수행한다. AnimBP와 Data Asset 변경은 `editor-guide.yaml`에 따라 에디터에서 별도로 작업한다.

마지막 사망 시 기존 Exit 정책을 유지한다. 빠른 방 이동에서 시체 연출이 끊길 수 있으며 방 이동 뒤 미획득 아이템은 복구하지 않는다. 정상 사망 이외의 방 해제나 Actor 제거에서 Loot가 발생하면 실패다.

현재 상태는 계획 작성이다. 최종 공유 시 실제 빌드 및 Listen Server + Client 1 PIE 결과를 기록한다.
