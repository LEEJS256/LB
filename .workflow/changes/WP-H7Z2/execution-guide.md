# HalfEatenZombie 제작 순서

`/Game/ThirdParty/G4GAssets/HalfEatenZombie` 원본이 있는 환경에서 [에디터 작업 목록](editor-guide.yaml)을 E01부터 E04까지 순서대로 진행한다. 판매자 원본과 기존 Swarm01 에셋은 유지한다.

캐릭터와 AnimBP를 연결한 뒤 공격 Montage를 만든다. 전용 GA가 이 Montage를 참조하고, 전용 MonsterData가 해당 GA를 부여한다. 마지막으로 캐릭터 BP에 MonsterData를 지정한다.

## CT-001 근접 공격 제한 시간

기존 ST_MonsterCombat의 1초 제한과 전용 Montage의 첫 타격 시점이 겹친다. 에디터를 닫고 CT-001을 일반 빌드한 뒤 E01~E04 산출물로 확인한다. 기존 에셋이 있으면 재생성하지 않는다. Room A의 PIE 세션에서만 임시 생성하며 배치를 저장하지 않는다.
