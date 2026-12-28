# WP-G5R2 해골 수호기사 방패 반격

계획 등록 시점의 코드는 PR #36이 들어간 master `dbfbb6c`와 `feature/stage01-elite-monsters`의 로컬 엘리트 에셋을 기준으로 확인했다. 실제 실행은 `BP_SkeletonGuardian`과 `DA_Monster_SkeletonGuardian`, Elite 방 기본 편성의 머지를 확인한 최신 master에서 시작한다. [선행 관계](../../planned/README.md)와 [엘리트 스킬 설계](../../../../LB-wiki/combat/stage01-elite-monster-skills.md).

## 실행 순서

1. CT-001에서 후보 데이터와 서버 활성화 계약을 만든다. CT-002에서 기존 StateTree에 선택을 연결하고 E01로 스킬이 없는 일반몹을 확인한다.
2. CT-003에서 전용 스킬 기반과 쿨타임·피격 중단을 준비한다. CT-004에서 방어 구간의 시작·정리와 방향 판정 계약을 연결한다.
3. CT-005에서 방어 중 정면 기본 근접 피해와 경직을 처리한다. E02에서 에셋을 연결한 뒤 E03을 실행한다. 에셋 저장 뒤 게임 코드와 변경 목록을 검토하고 에디터를 닫아 최종 빌드를 확인한다.

Workflow Manager의 코드 CT와 에디터 보호 에셋은 각각 검토한다. Timeout은 서버 PIE에서 대상 수호기사의 공격 Montage만 일시 정지해 재현한다. 중단은 같은 세션에서 Montage 중지나 측후방 피격으로 유도할 수 있다. 임시 조작은 PIE 세션에서 수행한다.

검증 기록에는 쿨타임 시작·만료 시각, 방향별 Health 변화와 피격 반응, 실패 원인, 방어 태그 해제와 다음 공격을 남긴다.
