# Asset and License Policy

외부 에셋은 다운로드 시점에 상업적 게임 배포, 수정, 플랫폼 패키징 권한을 확인한 뒤 저장소에 추가합니다. 출처를 기억에 의존하지 않습니다.

## 반입 규칙

- 라이선스 원문 또는 영수증을 프로젝트 외부의 안전한 보관소에도 보존합니다.
- 재배포 금지 에셋은 원본 파일을 공개 저장소에 올리지 않습니다.
- 생성형 AI 결과물은 사용한 서비스, 생성 날짜와 당시 약관을 기록합니다.
- 생성에 쓴 프롬프트와 도구 기록은 작업 자료로 따로 보관하고 공개 저장소와 배포본에 넣지 않습니다. 이 대장에는
  서비스·날짜·원본 파일·라이선스와, 시안을 만들 때 참고한 외부 자료의 주소를 남깁니다.
- 사람의 얼굴·목소리·상표·실제 주소가 포함된 자료는 별도 초상권/상표권/개인정보 검토를 거칩니다.
- 코드 라이선스와 콘텐츠 라이선스를 구분합니다.

## 에셋 대장

| 프로젝트 경로 | 제작자/출처 | 라이선스 | 취득일 | 수정 여부 | 증빙 위치 | 비고 |
|---|---|---|---|---|---|---|
| `/Game/Prototype/Textures/T_Photo_Asphalt_*` | ambientCG.com — Asphalt012 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/Asphalt/` | 골목 노면 |
| `/Game/Prototype/Textures/T_Photo_Concrete_*` | ambientCG.com — Concrete034 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/Concrete/` | 외벽/매장 벽 |
| `/Game/Prototype/Textures/T_Photo_Jangpan_*` | ambientCG.com — WoodFloor051 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/Jangpan/` | 원룸 장판 |
| `/Game/Prototype/Textures/T_Photo_MetalBrushed_*` | ambientCG.com — Metal032 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/MetalBrushed/` | 금속 표면 |
| `/Game/Prototype/Textures/T_Photo_Blanket_*` | ambientCG.com — Fabric022 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/Blanket/` | 침구 원단 |
| `/Game/Prototype/Textures/T_Photo_WoodDark_*` | ambientCG.com — Wood067 | CC0 1.0 | 2026-07-19 | 원본(2K JPG) | `Content/SourceArt/Photo/WoodDark/` | 가구 목재 |
| `/Game/Prototype/Textures/T_Photo_MarbleFloor_*` | ambientCG.com — Marble016 | CC0 1.0 | 2026-07-26 | 원본(2K JPG) | `Content/SourceArt/Photo/MarbleFloor/` | 부엌 상판 돌. `M_CounterStoneUV` |
| `/Game/Audio/S_*` (74종: 발소리 6면·문·노크·위층 사람·놀람·베드·덧댄 것) | OpenGameArt rubberduck 「100 CC0 SFX」 1·2·wood-metal, Kenney 「Impact Sounds」, Owlish Media 「Sound Effects Pack」 | CC0 1.0 | 2026-09-11 | 가공(피치·저역·겹침·되울림·루프 이음) | `Content/SourceArt/Audio/manifest.json`, `Scripts/curate_cc0_audio.py` | 원본 팩은 `Saved/AudioCC0/`에 두고 저장소에는 가공본만 둔다. 게임은 `IGAudio::Sample`로 찾고 없으면 합성기 |
| `/Game/Meshes/SK_ListenerCrawler`, `A_ListenerCrawler_{Crawl,Listen,Bang,Lunge}`, `DA_IGCharacterLODs` | 프로젝트 제작 (사진 참고 → gpt-image 기준 이미지 → TRELLIS.2 → Blender 표면 정리·접지 리깅) | 프로젝트 소유 | 2026-09-14 | 새 원본으로 교체 | `Content/SourceArt/Blender/SK_ListenerCrawler/`, `Scripts/blender/rig_crawler.py` | 12,000삼각형, 21개 뼈, 네 동작, 스켈레탈 LOD 네 단계. `Docs/BLENDER_PIPELINE.md` 「리깅된 인물」 |
| `Content/SourceArt/Reference/Listener/*` | Wikimedia Commons — 미 육군·해병대 낮은 포복 사진, 살아 있는 조각상 사진 | 파일별 공개 저작물·CC 라이선스, 참고 전용 | 2026-09-11 | 원본 | 파일명이 Commons 파일명 | 채택한 두 사진은 Marines low crawl to objective, 2010-09-24: [Wikimedia Commons / 미 해병대 사진](https://commons.wikimedia.org/wiki/File:Marines_low_crawl_to_objective_(5101777843).jpg), Lance Cpl. Thomas W. Provost, 미국 연방정부 저작물; Statue Vivante 19, 2004-11-13: [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Statue_Vivante_19.JPG), SophieMalraye / OlivierDaraam, 파일 페이지의 PD-self 공개 선언. 다른 사진의 라이선스까지 같은 것으로 간주하지 않는다 |
| `Content/SourceArt/AI/ListenerPhotoAnchor_20260914.png`, `ListenerTurnaround_20260914.png` | OpenAI 이미지 생성 | 생성 원본, 프로젝트 제작 자료 | 2026-09-14 | 원본 | 위 두 사진을 참고해 만들었다 | 가상 인물의 기준 이미지와 다각도·확대 시트. 게임 패키지에 직접 포함하지 않는다 |
| `/Game/Photo/Props/*` (9종: old_bed_frame, side_table_01, metal_office_desk, painted_wooden_chair_01, desk_lamp_arm_01, trashbag, cardboard_box_01, plastic_crate_01, utility_box_01) | polyhaven.com (포토그래메트리 스캔) | CC0 1.0 | 2026-07-19 | 원본(glTF, 1K 텍스처) | `Content/SourceArt/PhotoProps/` | 실물 스캔 소품 |
| `/Game/Meshes/SM_*` (30종: 생활 소품·밸브 손잡이·고양이·위층 사람·M5 공동 잔존물·목한수 근접 대치) | 직접 제작 (UE5 Geometry Script 절차 모델링) | 프로젝트 소유 | 2026-08-05 | 원본 | `Scripts/generate_meshes.py` | 회전체·베벨·불리언·스윕. ImageGen 비율 기준과 실제 치수 계약에 맞춰 절차 메시로 재구성 |
| `/Game/Meshes/SM_UnitDoorLeaf·WideL, SM_UnitDoorHardware·WideL, SM_UnitDoorFrame·Wide, SM_FireExtinguisherBox, SM_FireExtinguisher, SM_MailboxUnit, SM_CeilingLightRing·Dome, SM_FridgeBody·Door, SM_KitchenBaseRun, SM_DrumWasher, SM_KitchenWallUnits, SM_RangeHood, SM_Microwave, SM_KitchenSink, SM_InductionHob, SM_Wardrobe, SM_WallAirConditioner, SM_TrafficCone, SM_StoreCoolerBank·Door, SM_StoreGondola, SM_StoreCounter, SM_CardTerminal, SM_HotSnackWarmer, SM_ChestFreezer, SM_OpenShowcase, SM_ApartmentWindow, SM_VenetianBlind, SM_VideoIntercom, SM_WallSwitch, SM_ShoeCabinet, SM_VillaWindow, SM_UtilityPole, SM_GasMeterBox, SM_AcOutdoorUnit, SM_ConvexMirror, SM_TriangleKimbapA~D, SM_TobaccoCabinet, SM_WindowBar, SM_HotWaterDispenser, SM_TrashBin` (49종) | 직접 제작 (Blender 5.2 헤드리스 절차 모델링, Cycles 베이크) | 프로젝트 소유 | 2026-09-04 | 원본 | `Content/SourceArt/Blender/<이름>/`, `Scripts/blender/build_*.py` | 실제 치수·베벨·UCX 충돌·구운 D/N/ORM. `Docs/BLENDER_PIPELINE.md` |
| `/Game/Meshes/SM_DeliveryScooterRidden`, `SM_DeliveryScooter` | 프로젝트 제작 (gpt-image 시안 → TRELLIS.2 생성 → Blender 다듬기·베이크) | 프로젝트 소유 | 2026-10-07, 2026-10-08 다시 다듬음 | 원본 | `Content/SourceArt/AI/DeliveryScooter_20261002.png`, `DeliveryScooterParked_20261007.png`, `Content/SourceArt/Generated/DeliveryScooter*/`, `Content/SourceArt/Blender/<이름>/` | 골목 배달 오토바이. 기사가 탄 채 달리는 모델과 세워 둔 모델을 바꿔 쓴다. 첫째·둘째 낮에는 202호 정우가 탄 모델로 공동현관 옆 연석에 앉아 있다. 10월 8일에 생성 원본의 UV 이음매를 붙이고 6 mm 복셀 리메시 뒤 다시 줄였고, 세워 둔 쪽 배달통은 탄 쪽 색에 맞췄다. 충돌 없음(막힘 상자는 디렉터가 둔다) |
| `/Game/Meshes/SM_Elevator{CabSides,CabFront,CabBack,BackPanel,CabCeiling,CabFloor,DoorPanel,LandingFrame,Cop,CctvDome,FullLamp,ButtonLed}`, `/Game/Prototype/Materials/M_ElevatorMirror` | 프로젝트 제작 (gpt-image 시안과 텍스처 → Blender 절차 모델링·베이크, 거울 머티리얼은 에디터 파이썬) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/Elevator*_2026100{6,7}.png`, `Scripts/blender/build_elevator.py`, `Scripts/import_elevator_mirror.py` | 실제로 오르내리는 엘리베이터와 층별 문틀. 거울은 씬 캡처 결과를 보여 주는 언릿 머티리얼이다 |
| `/Game/Meshes/SK_YudamReflection`, `A_YudamReflection_{Idle,Walk,LookBack}` | 프로젝트 제작 (gpt-image 정면 기준 → TRELLIS.2 → Blender 리깅 `rig_walker.py`) | 프로젝트 소유 | 2026-10-06 | 원본 | `Content/SourceArt/AI/YudamFrontReference_20261006.png`, `Content/SourceArt/Generated/YudamReflection/` | 엘리베이터 거울에만 그리는 유담. 「만원」에서 거울 속에 늘어나는 사람도 이 모델이다. 2026-10-08에 스무딩 없이 다시 리깅해 팔의 셔츠색 조각을 없앴다 |
| `/Game/Meshes/SK_StairFoldedFigure`, `A_StairFoldedFigure_{Idle,Twitch,Lift}` | 프로젝트 제작 (gpt-image 시안 → TRELLIS.2 → Blender 리깅 `rig_folded.py`) | 프로젝트 소유 | 2026-10-06 | 원본 | `Content/SourceArt/AI/StairwellFoldedFigure_20261002.png`, `Content/SourceArt/Generated/StairFoldedFigure/` | 밤2 「뒤따르는 발」의 허리 꺾인 작업복 차림 |
| `/Game/Meshes/SK_MokHansooPatrol`, `A_MokHansooPatrol_{Idle,Walk,Run,Look,Freeze,Grab}` | 프로젝트 제작 (기존 목한수 이미지를 참고로 gpt-image 순찰 차림 정면 → TRELLIS.2 → Blender 리깅 `rig_walker.py`) | 프로젝트 소유 | 2026-10-06 | 원본 | `Content/SourceArt/Generated/MokHansooPatrol/source-front.png`, `Content/SourceArt/Blender/SK_MokHansooPatrol/` | 밤3 순찰하는 관리인의 걷기·달리기·굳기 |
| `/Game/Meshes/SM_StairSensorLight` | 프로젝트 제작 (gpt-image 시안 → Blender 절차 모델링·베이크, 발광은 돔에만) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/StairSensorLight{Off,Lit}_20261007.png`, `Scripts/blender/build_stair_sensor_light.py` | 계단탑 층 참의 원형 LED 센서등. 씬이 MID의 EmissiveStrength로 켜고 끈다 |
| `/Game/Meshes/SM_NoticeLightsOutA4` | 프로젝트 제작 (gpt-image 인쇄면 → Blender A4 판·테이프 베이크) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/NoticeLightsOut_20261007.png`, `Scripts/blender/build_notice_prints.py` | 1층 엘리베이터 옆 관리실 공지 「복도 소등 안내」. 인쇄 글자와 읽기 문구가 같다 |
| `/Game/Meshes/SM_NoticeEvictionA4` | 프로젝트 제작 (gpt-image 인쇄면 → Blender A4 판·테이프 베이크) | 프로젝트 소유 | 2026-11-03 | 원본 | `Content/SourceArt/AI/NoticeEviction_20261103.png`, `Scripts/blender/build_notice_prints.py` | 셋째 낮 4층 엘리베이터 옆에 관리인이 붙이는 「퇴거 요구서」. 인쇄된 기한을 읽은 뒤 속말이 되받는다 |
| `/Game/Meshes/SM_NoticeRoofRepairA4` | 프로젝트 제작 (gpt-image 인쇄면 → Blender A4 판·테이프 베이크) | 프로젝트 소유 | 2026-11-03 | 원본 | `Content/SourceArt/AI/NoticeRoofRepair_20261103.png`, `Scripts/blender/build_notice_prints.py` | 요구서의 엘리베이터 쪽 옆에 같이 붙는 관리실 공지 「옥상 누수 긴급 보수」. 사진 문자가 말하는 내일 오전 7시가 적혀 있다 |
| `/Game/Meshes/SM_StairFireDoorLeaf, SM_FireDoorCloserArm, SM_FireDoorCloserRod, SM_FireDoorPrints, SM_FireDoorWedge, SM_ExitSignLamp` | 프로젝트 제작 (gpt-image 시안·인쇄면 → Blender 절차 모델링·베이크, 고임목 윗면은 시안 사진을 펴서 씀) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/FireDoor{Concept,Sticker,Wedge}_20261007.png`, `ExitSignFace_20261007.png`, `Scripts/rectify_concept_faces.py`, `Scripts/blender/build_stair_fire_door.py` | 2·3·4층 계단 목의 방화문, 도어클로저 팔 두 마디, 양면 스티커, 고임목, 피난구 유도등 |
| `/Game/Meshes/SM_DoorPrints202, SM_Doorbells202, SM_DoorPrints303, SM_DawnDeliveryBag` | 프로젝트 제작 (gpt-image 인쇄면·시안 → Blender 판·초인종·가방 베이크, 가방 앞·옆면은 시안 사진을 펴서 씀) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/{Door202Note,Doorbells202,Door303Sign,DawnDeliveryBag}_20261007.png`, `Scripts/rectify_concept_faces.py`, `Scripts/blender/build_neighbor_doors.py` | 202호 쪽지와 무선 초인종 셋, 303호 안내문, 그 시간 303호 문 옆의 새벽배송 보냉 가방. 쪽지·안내문 글자와 읽기 문구가 같다 |
| `/Game/Meshes/SM_Bathroom{Toilet,Basin,MirrorCabinet,Shower,DoorLeaf,DoorFrame,TowelRail,CornerShelf,VentGrille}`, `SM_FloorDrain` | 프로젝트 제작 (gpt-image 시안 → Blender 절차 모델링·베이크) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/Bathroom{Concept,Toilet,Basin,MirrorCabinet,Shower,Door}_20261007.png`, `Scripts/blender/build_bathroom.py` | 403호 욕실의 비품과 문. 문짝 욕실 쪽 로제트에 누름 잠금 단추가 있다 |
| `/Game/Prototype/Textures/T_Bathroom{WallTile,FloorTile}_{D,N,R,A}`, `/Game/Prototype/Materials/M_BathroomWallTile_{X,Y}`, `M_BathroomFloorTile_XY` | 프로젝트 제작 (gpt-image 타일 → 잘라 1024로 축소, 노멀·거칠기·AO 파생, 월드 투영 머티리얼은 에디터 파이썬) | 프로젝트 소유 | 2026-10-07 | 가공(자르기·축소·맵 파생) | `Content/SourceArt/AI/Bathroom{WallTile,FloorTile}_20261007.png`, `Scripts/condition_ai_tiles.py`, `Scripts/generate_ai_pbr_maps.py`, `Scripts/import_bathroom_surfaces.py` | 욕실 벽 흰 유약 타일(한 장 25 cm), 바닥 회색 논슬립 타일(한 장 20 cm) |
| `/Game/Prototype/Textures/T_PocheonGranite_20260915_D` | 프로젝트 제작 (gpt-image 포천석 사진 → 1024로 줄이고 고운 알갱이 대비를 낮춘 파생본) | 프로젝트 소유 | 2026-09-15, 2026-10-19 다시 가공 | 가공(축소·고운 결 누그러뜨림) | `Content/SourceArt/AI/PocheonGranite_20260915.png`(원본, 바꾸지 않음), `Content/SourceArt/Retail/PocheonGranite_20260915.png`, `Scripts/soften_fine_detail.py --retail` | 공용부 복도·계단 바닥 600 mm 포천석. 검은 알갱이가 화면에서 1~3픽셀 점으로 찍혀 가만히 있어도 자글거리고 돌아보면 반짝였다. 반지름 2텍셀보다 고운 성분을 0.35배로, 무늬 대비를 0.5배로 줄였다. 같은 카메라에서 점 세기 49%, 돌아볼 때 남는 반짝임 44%가 줄고 밝기는 그대로다 |
| `/Game/Meshes/SM_RooftopDoorLeaf`, `SM_AnnexDoorLeaf`, `SM_RooftopDoorSign` | 프로젝트 제작 (gpt-image 시안·인쇄면 → Blender 절차 모델링·베이크) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/{RooftopDoor,AnnexDoorOutside,RooftopDoorSign}_20261007.png`, `Scripts/blender/build_rooftop_doors.py` | 옥상 철문(85 cm)과 5층 철문(88 cm), 옥상 철문 계단 쪽 안내판. 안내판 글자와 시안 글자가 같다 |
| `/Game/Meshes/SM_DoorBarrelBolt`, `SM_DoorBarrelBoltPin`, `SM_DoorBarrelBoltKeeper` | 프로젝트 제작 (gpt-image 시안 → Blender 절차 모델링·베이크) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/DoorBarrelBolt_20261007.png`, `Scripts/blender/build_rooftop_doors.py` | 5층 철문 안쪽 빗장의 몸통, 미는 막대, 문설주 옆면의 받이쇠 |
| `/Game/Meshes/SM_Note303{First,Second,Third,Last}` | 프로젝트 제작 (gpt-image 손글씨·인쇄면 → Blender 판·테이프 모델링·베이크) | 프로젝트 소유 | 2026-10-07 | 원본 | `Content/SourceArt/AI/Note303{First,Second,Third,Last}_20261007.png`, `Scripts/blender/build_notes303.py` | 303호가 403호 현관문 바깥에 붙이는 쪽지 넷. 종이 글자와 읽기 화면 문구가 같다. 마지막 쪽지는 에필로그 「403호 문」 그림을 찍을 때만 문에 붙인다 |
| `/Game/Meshes/SK_Neighbor303`, `A_Neighbor303_{Idle,Walk,LookBack}` | 프로젝트 제작 (gpt-image 정면 기준 → TRELLIS.2 → Blender 리깅 `rig_walker.py --profile resident`) | 프로젝트 소유 | 2026-10-08 | 원본 | `Content/SourceArt/AI/Neighbor303Front_20261008.png`, `Content/SourceArt/Generated/Neighbor303/` | 셋째 낮 계단에서 마주치는 303호. 가방 뒷면은 굽기 전에 검게 했다 |
| `/Game/Meshes/SK_Eoduksini`, `SK_Eoduksini_Skeleton`, `/Game/Prototype/Materials/MI_Eoduksini`, `/Game/Prototype/Textures/T_Eoduksini_{D,N,ORM}` | 프로젝트 제작 (gpt-image 점토 원형 → TRELLIS.2 → Blender 리깅 `rig_eoduksini.py`) | 프로젝트 소유 | 2026-10-08 | 원본 | `Content/SourceArt/AI/EoduksiniClay_20261008.png`, `Content/SourceArt/Generated/Eoduksini/` | 어둑시니 몸. 동작 없이 뼈 넷만 있고, 게임이 허리와 팔을 직접 돌린다 |
| `/Game/Meshes/SK_PolicePatrol`, `SK_PolicePatrol_Skeleton`, `A_PolicePatrol_{Idle,Walk,LookBack,Knock,Listen}`, `/Game/Prototype/Materials/MI_PolicePatrol`, `/Game/Prototype/Textures/T_PolicePatrol_{D,N,ORM}` | 프로젝트 제작 (gpt-image 정면 기준 → TRELLIS.2 → Blender 리깅 `rig_walker.py --profile officer`) | 프로젝트 소유 | 2026-10-12 | 원본 | `Content/SourceArt/AI/PolicePatrolFront_20261012.png`, `Content/SourceArt/Generated/PolicePatrol/` | 셋째 아침 5층 현장 확인에 오는 순찰 경찰관. 벽을 세 번 두드리는 동작과 귀를 대는 동작이 있다 |
| `/Game/Meshes/SK_PaperGuest`, `SK_PaperGuest_Skeleton`, `/Game/Prototype/Materials/MI_PaperGuest`, `/Game/Prototype/Textures/T_PaperGuest_{D,N,ORM}` | 프로젝트 제작 (gpt-image 정면 기준 → TRELLIS.2 → Blender 리깅 `rig_eoduksini.py --keep-color`) | 프로젝트 소유 | 2026-10-12 | 원본 | `Content/SourceArt/AI/PaperGuestFront_20261012.png`, `Content/SourceArt/Generated/PaperGuest/` | 문 밖 손님의 종이 몸. 원기둥에 종이를 붙인 예전 몸을 바꿨다. 얼굴 자리에 SM_DoorDeliveryMagnet이 붙는다 |
| `/Game/Meshes/SM_SeoVoiceRecorder`, `/Game/Prototype/Materials/MI_SeoVoiceRecorder`, `/Game/Prototype/Textures/T_SeoVoiceRecorder_{D,N,ORM}` | 프로젝트 제작 (gpt-image 시안 → Blender 절차 모델링·베이크) | 프로젝트 소유 | 2026-10-12 | 원본 | `Content/SourceArt/AI/SeoVoiceRecorder_20261012.png`, `Scripts/blender/build_seo_recorder.py` | 5층 첫 판재 더미 밑에 끈만 나와 있는 서일영 소형 녹음기. 윗면에만 석고 가루가 있고 스피커 구멍은 점 격자로 구웠다 |
| `/Game/Meshes/SK_Lining`, `SK_Lining_Skeleton`, `/Game/Prototype/Materials/MI_Lining`, `/Game/Prototype/Textures/T_Lining_{D,N,ORM}` | 프로젝트 제작 (gpt-image 시안 → 몸통 속 덩어리는 TRELLIS.2 생성, 막 판·철골 띠·다리·발은 Blender 절차 모델링, 리깅 `rig_lining.py`) | 프로젝트 소유 | 2026-10-13, 2026-10-15 다시 지음, 2026-10-19 다리·발을 막 판과 철골 띠로 다시 지음 | 원본 | `Content/SourceArt/AI/Lining{FoldedSheets,LegPadSheet,StepInSitu}_20261019.png`, `Content/SourceArt/AI/LiningTurnaround_20261015.png`, `Content/SourceArt/Generated/LiningBody/`, `Content/SourceArt/AI/Lining{ModelSheet,InSitu,FoamTile,MembraneTile,SteelTile}_20261013.png`, `Content/SourceArt/T_Lining{Foam,Membrane,Steel}_{D,N,R,A}.png`, `Scripts/blender/rig_lining.py` | 벌어진 벽을 몸으로 덮는 괴이(「302호에 남은 짐」). 방수막 큰 판이 겹쳐 덮이고 둘레로 처진 낮고 넓은 방음재 뭉치에 다리 넷. 다리는 눌린 ㄷ자 철골 띠를 막 판이 틈을 두고 감았고 위에 걸친 판이 처지며, 발은 짚는 면에 눌려 퍼진 방음재 덩어리에 막이 흘러내린 꼴이다. 동작은 굽지 않고 게임이 뼈를 직접 놓는다(몸 살 처짐·물갈퀴·발 막·몸 둘레 막 뼈 포함). 방음재 타일은 채도를 반으로 내려 다시 구웠다 |
| `/Game/Meshes/SK_Jeongwoo`, `SK_Jeongwoo_Skeleton`, `A_Jeongwoo_{Idle,Walk,LookBack,Carry,CarryIdle,Crouch,Brace,HoldDoor}`, `MI_Jeongwoo`, `T_Jeongwoo_{D,N,ORM}` | 프로젝트 제작 (gpt-image 정면 기준 → TRELLIS.2 → Blender 리깅 `rig_walker.py --profile mover`) | 프로젝트 소유 | 2026-10-13 | 원본 | `Content/SourceArt/AI/JeongwooFront_20261013.png`, `Content/SourceArt/Generated/Jeongwoo/` | 걸어 다니는 202호 정우. 상자 나르기·쪼그려 앉기·판 받치기·문 잡기 동작이 있다. 오토바이에 탄 모습은 예전 `SM_DeliveryScooterRidden` 그대로다 |
| `/Game/Meshes/SM_InnerRoom{Cot,Cabinet,Workbench}`, `SM_HandCart`, `SM_WasteSack`, `SM_StorageBox`, `SM_RemovedBoards`, `SM_BareBulb`, `SM_LinedWallPanel{A,B}` | 프로젝트 제작 (gpt-image 시안과 타일 → Blender 절차 모델링·베이크) | 프로젝트 소유 | 2026-10-13 | 원본 | `Content/SourceArt/AI/{FoldingCot,SteelCabinet,HandCart,SacksBoxes}_20261013.png`, `{CotCanvas,BlanketFloral,CabinetPaint,WorkbenchPlywood,WovenSack}Tile_20261013.png`, `Content/SourceArt/T_{CotCanvas,BlanketFloral,CabinetPaintGrey,WorkbenchPlywood,WovenSack}_*.png`, `Scripts/blender/build_inner_room.py` | 관리실 안쪽 방의 간이침대·보관함·작업대·손수레·마대·상자·떼어 낸 판재·백열등과 벽에 덧댄 방음 판 |
| `/Game/Meshes/SM_AccessHatch{Frame,Door}{S,M,L}`, `SM_HatchSealPlug`, `SM_CoverPiece{A,B,C}`, `SM_CoverFlap{A,B}`, `SM_CoverFrame`, `SM_CoverClamp`, `SM_ToolPouch`, `SM_GlovePouch`, `SM_InspectionOverlayBoard`, `SM_BentShieldSheet`, `SM_FinishBoard`, `SM_TimberWedge` | 프로젝트 제작 (gpt-image 시안 → Blender 절차 모델링·베이크, 덮개 앞면은 시안 그림을 덮개 전체 좌표로 펴서 조각마다 굽는다) | 프로젝트 소유 | 2026-10-13 | 원본 | `Content/SourceArt/AI/{AccessHatch,AccessCoverFront,ToolPouch}_20261013.png`, `Scripts/blender/build_leftover_props.py` | 벽 점검구 세 크기, 덧댄 것이 눌러 막은 자리, P6 덮개 조각·틀·고정쇠, 오빠의 공구 주머니, 정우의 장갑 주머니, 5층 점검 자리 덧판과 차폐판, 302호 마감판과 쐐기 |
| `/Game/Meshes/SM_LeftoverLabel{Jeongwoo,Doha,Marked}`, `SM_CollectionNoticePrint` | 직접 제작 (PIL 인쇄면, 손글씨는 나눔손글씨 펜 · 인쇄는 맑은 고딕 → Blender 판 베이크) | 프로젝트 소유. 나눔손글씨 펜은 SIL Open Font License 1.1 | 2026-10-13 | 원본 | `Content/SourceArt/LeftoverPrints/*.png`, `Scripts/build_leftover_prints.py`, `Scripts/blender/build_leftover_props.py` | 상자 이름표 셋과 1층 「대형 폐기물 수거 안내」. 종이 글자와 읽기 화면 문구가 같다 |
| `/Game/Meshes/SM_Annex{OverlayTop,JointTape,JointTorn,Batten,InnerFixings,AngleClip,BraceFrame}`, `SM_HammerDent` | 프로젝트 제작 (gpt-image 시안 → 시안 면을 잘라 펴서 Blender 판·철물 모델링·베이크) | 프로젝트 소유 | 2026-10-14 | 원본 | `Content/SourceArt/AI/{AnnexWallLayers,SteelBraceFrame}_20261014.png`, `Content/SourceArt/AnnexWall/*.png`, `Scripts/crop_annex_wall_textures.py`, `Scripts/blender/build_annex_wall_props.py` | 밤4 5층 시신 벽 칸에 덧댄 판·이음 테이프·각재, 떼어 낸 뒤의 안쪽 판 나사와 ㄱ자 철물, 무릎 마디를 거는 경량 철골 틀, 빗나간 망치 자국 |
| `/Game/UI/Textures/T_EpilogueDoorNote_D` | 직접 제작 (게임 안 렌더 `Run-EpilogueDoorStill.ps1`) | 프로젝트 소유 | 2026-10-08 | 원본 | `Content/SourceArt/T_EpilogueDoorNote_D.png` | 에필로그 「403호 문」 정지 화면. 마지막 쪽지만 붙은 403호 문이고, 호수 표찰은 들지 않는다 |
| `/Game/Prototype/Textures/T_StairWetBootprints_M`, `/Game/Prototype/Materials/M_StairWetBootprints` | 프로젝트 제작 (gpt-image 마스크 → 회색조 축소, 데칼 머티리얼은 에디터 파이썬) | 프로젝트 소유 | 2026-10-07 | 가공(회색조·512px·흐림 1.2px) | `Content/SourceArt/AI/StairWetBootprints_20261007.png`, `Scripts/import_stair_bootprints.py` | 「뒤따르는 발」이 남기는 젖은 작업화 자국 |
| `/Game/Meshes/SM_PocketFlashlight`, `SM_ServicePressurePanel` | 프로젝트 제작 (gpt-image 형태 참고·바탕 그림 → Blender 모델링·베이크) | 프로젝트 소유 | 2026-10-02 | 원본 | `Content/SourceArt/AI/PocketFlashlight_20261002.png`, `PlasterPressure_20261002.png`, `Scripts/blender/build_pocket_flashlight.py`, `build_service_pressure_panel.py` | 현관 손전등과 들뜬 보수판 |
| `/Game/Meshes/SM_ListenerEntityCrawl, SM_AlleyCatRun, SM_MokHansooFigure, SM_FinalCavityRemains` | 프로젝트 제작 (기준 시트 한 칸 → TRELLIS.2 형상 생성 → Blender 다듬기) | 프로젝트 소유. TRELLIS.2 가중치 MIT(Microsoft, Comfy-Org 재포장), DINOv3 Meta 제한 허가, BiRefNet MIT | 2026-09-08 | 원본 | `Content/SourceArt/Generated/<이름>/<시도>/generation.json`, `Scripts/generate_3d_comfy.py`, `Scripts/blender/refine_generated.py` | 입력은 우리 기준 시트뿐. Hunyuan3D는 한국 제외 라이선스라 쓰지 않는다 |
| `/Game/Prototype/Textures/T_<Blender 에셋>_{D,N,ORM,E}` · `/Game/Prototype/Materials/M_IGBakedProp, MI_*` | 직접 제작 (Cycles 베이크, UE 마스터 재질 인스턴스) | 프로젝트 소유 | 2026-09-04 | 원본 | `Scripts/import_blender_assets.py` | 에셋마다 한 세트. ORM은 AO·거칠기·금속성 채널 |
| `/Game/Prototype/Textures/T_Label*` | 직접 제작 (System.Drawing) — 가상 브랜드, 실제 상표 미사용 | 프로젝트 소유 | 2026-07-25 | 원본 | `Scripts/Create-RetailGraphics.ps1`, `Scripts/Prepare-AIArt.ps1` | 제품 라벨 아트 |
| `Content/SourceArt/Labels/Store/CigarettePacks.png` (담뱃갑 앞면 8) | 직접 제작 (PIL) — 가상 브랜드, 실제 상표·전화번호 미사용, 담뱃갑 경고면은 글자만 | 프로젝트 소유 | 2026-09-08 | 원본 | `Scripts/create_store_product_art.py` | 담배 진열장 빌더가 담뱃갑 앞면에 붙여 굽는 입력. 게임 텍스처로 직접 쓰지 않는다 |
| `/Game/Prototype/Textures/T_Sign* · T_Poster* · T_Note*` | 직접 제작 (System.Drawing + 시스템 폰트) | 프로젝트 소유 | 2026-07-19 | 원본 | `Scripts/Create-SignTextures.ps1` | 한글 간판·포스터 |
| `/Game/Prototype/Textures/T_(Jangpan·Wallpaper·…)_{D,N,R}` | 직접 제작 (절차 생성) | 프로젝트 소유 | 2026-07-19 | 원본 | `Scripts/generate_surface_textures.py` | 사진 텍스처 폴백 |
| `Source/IndieGame/UI/Fonts/Pretendard-{Regular,SemiBold}.otf` | orioncactus / Pretendard 1.3.9 | SIL Open Font License 1.1 | 2026-08-12 | 원본 | `Source/IndieGame/UI/Fonts/OFL-Pretendard.txt` | 설정·대화·본문·보조문구. 패키지 실행 파일 옆 `UI/Fonts`에 NonUFS 스테이징 |
| `Source/IndieGame/UI/Fonts/GowunBatang-Bold.ttf` | Yanghee Ryu / Google Fonts | SIL Open Font License 1.1 | 2026-08-12 | 원본 | `Source/IndieGame/UI/Fonts/OFL-GowunBatang.txt` | 타이틀·장면 제목 전용. 패키지 실행 파일 옆 `UI/Fonts`에 NonUFS 스테이징 |
| `Source/IndieGame/UI/Fonts/NotoSans{JP,SC,TC}-Regular.otf` | Adobe·Google / Noto Sans CJK 지역 서브셋(github.com/notofonts/noto-cjk, Sans/SubsetOTF) | SIL Open Font License 1.1 | 2026-10-13 | 원본 | `Source/IndieGame/UI/Fonts/OFL-NotoSansCJK.txt` | 일본어·중국어 간체·번체 화면 글자. 한국어 서체에 없는 가나·한자를 언어별 지역 자형으로 채운다. 패키지 실행 파일 옆 `UI/Fonts`에 NonUFS 스테이징 |

ambientCG 자료는 CC0 1.0(상업적 사용·수정·재배포 허용, 출처 표기 불요)입니다. 내려받은 zip은 `Scripts/Get-PhotoTextures.ps1`이 풀 때만 쓰고 저장소에는 두지 않으며, 풀어 둔 JPG가 `Content/SourceArt/Photo/`에 있습니다.

두 한글 서체는 OFL 1.1에 따라 상업적 사용·수정·재배포가 가능하며 폰트 파일과
라이선스 원문을 함께 배포한다. Pretendard는 내비게이션과 긴 문장의 중립적
가독성을, 고운바탕 Bold는 「없는 층」 제목의 문학적 긴장만 담당한다. 의미 있는
본문을 생성 이미지에 굽지 않는 기존 원칙은 그대로 유지한다.

## 생성형 이미지 아트워크

OpenAI 이미지 생성으로 생성하고 각 항목의 생성 방식과 날짜를 아래 기록에
남겼습니다. `Scripts/Prepare-AIArt.ps1`로 크롭·리샘플·미세문구 재작성을
진행하며, 원본은 `Content/SourceArt/AI/`에 그대로 보관합니다.

| 원본 | 산출 텍스처 | 내용 |
|---|---|---|
| `LabelWater_raw.png` | `T_LabelWater_D` | 새벽샘물 생수 라벨 (미세문구 재작성) |
| `SignMain_raw.png` | `T_SignMain_D` | 새벽24 무영로점 파사드 간판 |
| `SheetBottles.png` | `T_LabelGreenTea_D` · `T_LabelBarley_D` · `T_LabelSoda_D` | 음료 라벨 3종 (산들녹차·구수한보리·톡소다). 넷째 칸 새벽이슬 소주 라벨은 쓰는 곳이 없어 2026-10-07에 뺐다 |
| `SheetSigns.png` | `T_SignLaundry_D` · `T_SignHair_D` · `T_SignHof_D` · `T_SignSuper_D` · `T_SignPC_D` · `T_SignKaraoke_D` | 골목 상가 간판 6종 |
| `SheetPosters.png` | `T_PosterSale_D` | 편의점 1+1 포스터. 나머지 세 칸(라면 포스터·골목 전단·월세 공지)은 쓰는 곳이 없어 2026-10-07에 뺐다 |
| `SheetPaperNotes_v2.png` | `T_PaperClean_V2_D` · `T_PaperOld_V2_D` | 빈 종이 네 칸 가운데 깨끗한 종이와 낡은 종이 둘만 쓴다. 한국어와 영수증 정보는 런타임 텍스트로 표시 |
| `SheetHorrorSurfaceBlends.png` | `T_DecalDampWallpaper_D` | 네 칸 가운데 젖은 벽지 얼룩 한 칸만 쓴다(`M_DecalDampWallpaper`). 마젠타 키 제거 후 RGBA 마스크드 오버레이로 사용 |
| `SheetEvidenceProps.png` | 직접 텍스처로 사용하지 않음 | 뿔테 안경·점검봉·금 간 휴대폰·편의점 봉지를 한 장에 그린 형상·재질 기준. 지금은 금 간 휴대폰(`SM_CrackedPhone`)만 이 시트로 만든다 |
| `SheetAlleyCatPoseReference.png` | 직접 텍스처로 사용하지 않음 | 동일한 고등어태비의 좌측 달리기·정면 3/4·정지·후면 3/4 비례 기준. `SM_AlleyCatRun` 정적 메시로 재구성 |
| `SheetFirstPersonKnockPhases_v1.png` · `v1_RGBA.png` · `SheetFirstPersonKnockPhases_v2.png` · `v2_RGBA.png` | `T_FPHandKnock0_D` · `T_FPHandKnock1_D` · `T_FPHandKnock2_D` · `T_FPHandKnock3_D` | M0 Q/B 두드리기의 같은 오른손·후드 소매 준비/예비/접촉/반동 4단계. v1은 화면 안 소매 절단면 때문에 증빙 전용, v2가 런타임 원본. UI-space 전용 RGBA이며 문·벽·인물·동물·배경을 평면으로 대체하지 않음 |
| `SheetRooftopUnlockedPadlockKeysReference.png` | 직접 텍스처로 사용하지 않음 | 금속 열쇠와 분리링의 형상 기준. 관리실 열쇠 꾸러미 `SM_BoothKeyring`(`Scripts/blender/build_utility_fixtures.py`)을 만들 때 대조했다 |
| `TextureP3CabinetPaintedSteel.png` | `T_P3CabinetPaintedSteel_D` | 회녹색 도장 아연강판과 억제된 습기·잔흠집 알베도. `M_P3CabinetMetalUV`로 넷째 밤의 밸브 손잡이·캐스터·조율 망치에 적용 |
| `TextureAlleyCatTabby.png` | `T_AlleyCatTabby_D` | 고등어태비 단모와 좁은 줄무늬의 저채도 알베도. `M_AlleyCatTabbyUV`로 단일 풀 고양이에 적용 |
| `TextureCarrierBagFilm.png` | `T_CarrierBagFilm_D` | 가상 옅은 청색 무늬가 있는 편의점 LDPE 박막. 구매 봉지(`M_CarrierBagFilm`)와 공사 비닐(`M_ConstructionFilm`)이 같이 쓴다 |
| 위 재질 스캔 3종(고양이·봉지·도장 강판)의 `T_*_D` | `T_*_{N,R,A}` 9종 · `T_P3CabinetPaintedSteel_W` | `generate_ai_pbr_maps.py`로 만드는 PBR 동반 채널 10종. 젖음 맵은 알베도·거칠기·노멀 블렌드에 함께 쓴다 |
| `ApplicationIcon_20260930.png` | `Build/Windows/ApplicationIcon.png` · `Application.ico` | 새벽 빌라 옥상의 무단 증축 옥탑방에 불이 하나 켜진 Windows 배포 아이콘. `prepare_application_icon.py`가 옥탑방 쪽을 잘라 1024px 등급 PNG와 16~256px 7단계 ICO를 만든다 |
| `DialogueHUDConcept_v1.png` | 제거됨 (2026-10-20) | 폐기된 대화창 시안. 현재 구현·소품 배치의 기준은 `Docs/UI_STYLE_GUIDE.md`와 최신 실제 캡처를 따른다 |
| `TextureHudDialogueFilm.png` | 제거됨 (2026-10-20) | 글자 뒤가 자글거려 2026-10-19에 자막 바탕에서 뺀 필름 스캔. 파생 PNG와 `T_HudDialogueFilm_D`에 이어 원본도 제거했다 |
| `TextureMissingFloorJournalPaper_v1.png` | `T_MissingFloorJournalPaper_D` | 「듣는 것들」 전체 화면의 무문자 장부 종이 표면. 16:9 정면 스캔 질감만 쓰고 모든 한글·출처 카드·썸네일·교차선은 런타임이 그린다. UI 그룹·NoMipmaps·Clamp·비스트리밍으로 임포트 |
| `TextureAudioCalibrationWall_v1.png` | `T_AudioCalibrationWall_D` | 첫 실행 소리·밝기 보정판의 무문자 청흑색 빌라 벽면. 저대비 광물 결만 낮은 알파로 사용하고 한글·눈금·암부 계조는 전부 런타임 HUD가 그린다. UI 그룹·NoMipmaps·Clamp·비스트리밍으로 임포트 |
| `ApartmentVisualTarget_v1.png` | 원룸 비주얼 아트 디렉션 기준 이미지 | 실제 Shipping 원룸 캡처의 카메라·동선·가구·HUD는 유지하고, 주황 스탠드와 청록 새벽광, 낡은 벽지·장판의 물성, 국부 습기 흔적만 보강한 목표 시안. 런타임 텍스처로 직접 사용하지 않음 |
| `TextureApartmentWallpaperVintage.png` | `T_ApartmentWallpaperV2_D` | 2000년대 초 한국 빌라의 저가 아이보리 엠보싱 벽지 알베도. 전용 N/R/A 채널과 `M_Wallpaper_X/Y/Ceil`에 연결 |
| `MaskApartmentWallPatina.png` | `T_ApartmentWallPatina_M` | 원룸 하부 모서리에 제한한 습기·들뜸 마스크. `M_ApartmentWallPatina`의 불투명도·색·거칠기 변화에 사용하고 충돌 없는 근거리 평면으로 배치 |
| `SheetMissingFloorEnvironmentReference.png` | 직접 텍스처로 사용하지 않음 | 「없는 층」의 같은 빌라 외관·4F 복도·불법 5층·옥상 통로의 카메라·재료·노출 기준. 실제 충돌 지오메트리는 코드가 소유 |
| `SheetListenerEntityAnatomyReference.png` | `SM_ListenerEntityCrawl` | 위층 사람의 정·측·상·3/4 인체 연결 기준. 얼굴·피부·고어 없이 연속 3D 메시와 건식 석고 PBR로 재구성 |
| `ListenerEntityFrontCutout.png` | `T_SpriteListenerFront_{D,N,R,A}` · `M_SpriteListenerFront` | 위층 사람의 정면 복도 판독용 PBR 레이어. 1.6m에서 켜고 활성화 뒤 1.25m까지 유지하며, 3D 셸·그림자는 계속 보존하고 측면에서는 숨김 |
| `SheetListenerEntityCrawlPhases.png` | `T_SpriteListenerCrawl0..3_{D,N,R,A}` · `M_SpriteListenerCrawl0..3` | 같은 인물의 좌우 팔꿈치 지지·중앙 지지·회복 네 자세. 속도 연동 1.6~6fps, 정지 프레임 유지, 응답 노크 대기 시 중앙 자세 고정 |
| `TextureMissingFloorDryPlaster.png` | `T_MissingFloorDryPlaster_{D,N,R,A}` | 불법 5층과 존재의 건식 석고 표면. 조명 없는 타일 알베도에서 PBR 동반 채널 생성 |
| `SheetMissingFloorResidueMasks.png` | `T_MissingFloorHandprints_M` · `T_MissingFloorDragTrails_M` · `T_MissingFloorDustJoint_M` · `T_MissingFloorCavityScratches_M` | 손자국·끌림·분진 이음·공동 긁힘 값 마스크. 실표면에 masked 블렌드 |
| `SheetMissingFloorDistantCharacters.png` | `T_SpriteSeo_D` · `T_SpriteMok_D` | 접근 불가 12m 이상 고정 컷용 RGBA 인물. 네 칸 가운데 서일영과 목한수만 자른다 |
| `SheetMissingFloorHeroPropsReference.png` | `SM_TuningHammer` · `SM_TunerToolCart` · `SM_ComplaintLedger` · `SM_CalendarJournal` | 조율 렌치·공구 카트·민원 원장·달력 일지의 실제 두께·접지·시차를 가진 3D 프롭 기준 |
| `TextureVillaStairCheckerPlatePaintedSteel.png` | 미사용 (증빙 보존) | v1. 계약은 전부 통과했으나 손전등 프레임에서 디딤판이 매끈한 판으로 보여 폐기. 계조 범위가 11%뿐이라 게인으로도 살아나지 않았다 |
| `TextureVillaStairCheckerPlatePaintedSteel_v2.png` | `T_MissingFloorSteelStair_{D,N,R,A}` | 도장 체커플레이트 철제 계단 디딤판. `Footstep.MetalStair` 표면이 복도 콘크리트로 그려지던 것을 교체한다. 55cm 타일에 다이아몬드 16개(피치 34mm), 거칠기 0.68로 콘크리트(0.9+)와 손전등 반사가 갈린다 |
| `TextureRooftopUrethaneWaterproofing.png` | `T_RooftopWaterproofing_{D,N,R,A}` | 옥상 녹색 우레탄 방수 도막. `Footstep.Rooftop` 전용이며 1.5m 타일. 물 고임 자국은 이미지에 굽지 않고 균일 분포로만 둔다 |
| `TextureApartmentEntranceDoorCharcoalSteel.png` | `T_UnitDoorPaintedSteel_{D,N,R,A}` | 세대 현관문 문짝의 무광 도장 강판. 브러시드 스테인리스를 대체하며 밴드·인레이·레버·도어록·도어스코프는 기존 3D 기하를 유지한다. 발치 마모는 타일이 아니라 별도 masked 평면 |
| `SheetVillaCorridorFixturesReference.png` | 직접 텍스처로 사용하지 않음 | 세대 현관문·우편함 3x3·소화전함·천장 LED 등의 비례·재질 기준. Blender 절차 메시로 재구성 (2026-09-04) |
| `SheetOneroomKitchenAppliancesReference.png` | 직접 텍스처로 사용하지 않음 | 소형 냉장고·빌트인 주방·전자레인지·인터폰 기준. `SM_FridgeBody·Door`, 주방 7종으로 재구성 |
| `SheetStoreFixturesReference.png` | 직접 텍스처로 사용하지 않음 | 편의점 음료 냉장고·곤돌라·평대 냉동고 기준. `build_store_fixtures.py` 7종으로 재구성 (2026-09-08) |
| `SheetApplianceControlPanels.png` | `panels/{DoorLockKeypad,MicrowavePanel,WasherPanel,IntercomFace}.png` | 도어락 키패드·전자레인지·세탁기·인터폰 앞면 정면 텍스처. 세탁기·전자레인지 메시에 `image_quad`로 붙여 굽는다. 한글은 헤드라인급이라 검수만 했다 |

## 아틀라스·LOD·물리 배치 계약

인쇄 아트 25장은 `Content/SourceArt/Atlas/`의 공유 페이지로 묶고, 절차
메시와 스캔 프롭은 등급별 삼각형 예산과 저작 LOD 체인을 받는다. 코드로
배치한 월드 지오메트리는 물리적으로 불가능한 배치가 없는지 검사를 통과해야
한다. 세 계약의 수치·검사·실행 순서는 `ASSET_OPTIMISATION.md`에 있다.

한 번의 생성에 5분이 걸리므로 낱장 대신 **격자 시트**로 묶어 뽑고 슬라이스합니다.
현재 124장의 파생 텍스처(기존 75장 + 없는 층 PBR·마스크·디테일 48장 + 최초 실행 보정 배경 1장)와
증거·생물·설비·인체·사고 프롭 기준 시트를 관리합니다. 2026-08-06
추가분은 생성 실패를 그대로 채택하지 않고 슬리퍼 밑창과 빗물 때를 각각
한 차례 수정 생성했습니다.

운용 규칙:

1. **가상 브랜드만.** 프롬프트에 실존 상표·로고·브랜드 색 조합을 요구하지 않으며,
   생성물에 실존으로 보이는 이름이 섞여 들어오면 `Prepare-AIArt.ps1`의 패치
   단계에서 덮어쓴다. 새벽샘물 라벨의 제조원/판매원·본문 카피가 그 사례다.
2. **헤드라인 한글은 검수, 본문 한글은 재작성.** ImageGen은 짧은 한글 제목은
   정확히 렌더하지만 본문은 지어낸다. 제목은 눈으로 확인하고, 의미가 있는
   본문은 Malgun Gothic으로 직접 다시 그린다.
3. **원본을 지우지 않는다.** `Content/SourceArt/AI/`의 `*_raw.png`는 어떤 픽셀이
   생성물이고 어떤 픽셀이 우리 것인지 추적하기 위한 증빙이다.
4. 생성형 이미지의 저작권 지위는 관할에 따라 다르므로, 배포 전 이 표의 항목을
   다시 검토한다.
5. **정사 물증을 그림으로만 고정하지 않는다.** 흔적은 마스크드 평면과
   거칠기 변화로, 안경·점검봉·휴대폰은 실제 정적 메시와 런타임 상태로
   구현한다. 기준 시트는 형상·마모 참고이며 카메라에 직접 노출하지 않는다.

### 원룸 비주얼 패스 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-06
- 보존 원본: `Content/SourceArt/AI/ApartmentVisualTarget_v1.png`,
  `TextureApartmentWallpaperVintage.png`, `MaskApartmentWallPatina.png`
- SHA-256: 목표 시안
  `01562DEE4BCD53C9A44663AEADB81BAB5B582FABD26D82071BBE91FDFB55CBA5`,
  벽지 `464803BCFE96602303AF292E03FC5308C46C972EC9249B6C78CFAB5CFA91BB03`,
  파티나 `1C8D8B6E1F9849DE838A67BC3D712E71B6ECA5F39D2412A815377BDC04773D17`
- 적용: `Build-ArtAssets.ps1 -ApartmentVisualOnly`가 5개 텍스처와 4개
  머티리얼을 빌드·감사한다. 파티나는 두 곳에만 국부 배치하고 9.5m에서
  컬링하며, 조명·상호작용·충돌·서사 상태에는 영향을 주지 않는다.

### Windows 배포 아이콘 생성 기록

- 도구: OpenAI 이미지 생성(gpt-image)
- 생성일: 2026-09-30. 옛 이야기의 물탱크 점검구 아이콘(2026-08-05)을 바꿨다
- 보존 원본: `Content/SourceArt/AI/ApplicationIcon_20260930.png`
- 파생: `Build/Windows/ApplicationIcon.png`, `Build/Windows/Application.ico`
- 처리: `Scripts/prepare_application_icon.py --crop 0.20 0.12 0.80 0.72`가 옥탑방과
  꼭대기층을 잘라 정사각형으로 맞추고 중간톤 감마, 대비·채도·샤프닝을 고정값으로
  건 뒤 16/24/32/48/64/128/256px ICO 디렉터리를 만든다.
- 검수: 밝은·어두운 작업 표시줄에서 16~48px을 보고 옥탑방 벽과 창 불빛이 남는지
  확인했다.

### 벽지 얼룩·증거 소품 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-03
- 보존 원본: `Content/SourceArt/AI/SheetHorrorSurfaceBlends.png`,
  `SheetEvidenceProps.png`
- 파생: 젖은 벽지 오버레이 1장, 금 간 휴대폰 절차 메시 1종
- 적용: `Scripts/Build-ArtAssets.ps1`이 소스 분리, PBR 파생, 텍스처 임포트,
  마스크드 머티리얼 생성과 Geometry Script 메시 베이크를 순서대로 수행한다.
  마지막 UAsset 감사에서 LOD·해상도·압축·재질 입력과 텍스처 연결을 검사한다.

### 골목 고양이·봉지 재질 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-03
- 보존 원본: `SheetAlleyCatPoseReference.png`, `TextureAlleyCatTabby.png`,
  `TextureCarrierBagFilm.png`
- 파생: 1024 알베도 2장, Geometry Script 정적 고양이 1종
- 적용: 고양이는 0.9~1.35초 풀 이벤트용 단일 정적 메시로 사용하고,
  애니메이션 파이프라인을 추가하지 않는다. 봉지 재질은 구매 봉지와
  공사 비닐이 같이 쓴다.
- 폴백: 메시·머티리얼 미베이크 환경에서는 기존 여섯 도형 고양이와
  유리 봉지 프록시를 유지해 진행을 차단하지 않는다.

### 밸브 손잡이·도장 강판 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-03
- 보존 원본: `Content/SourceArt/AI/TextureP3CabinetPaintedSteel.png`
- 파생: `T_P3CabinetPaintedSteel_D`, `M_P3CabinetMetalUV`,
  `SM_P3ValveWheelLarge`, `SM_P3ValveWheelSmall`
- 적용: 이름은 옛 급수 서비스함(P3)에서 왔다. 서비스함은 옛 이야기와 함께
  빠졌고, 18/12cm 오륜 밸브 손잡이 둘만 넷째 밤 설비와 관리실 수직관에 남았다.

### 관리 열쇠 기준 이미지 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-03
- 보존 원본:
  `Content/SourceArt/AI/SheetRooftopUnlockedPadlockKeysReference.png`
- 적용: 옛 이야기의 옥상 자물쇠 메시는 지웠다. 이미지는 관리실 열쇠 꾸러미
  `SM_BoothKeyring`의 금속 열쇠와 분리링을 대조하는 데만 쓴다.

### CH02 종이 시트 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-07-26
- 보존 원본: `Content/SourceArt/AI/SheetPaperNotes_v2.png`
- 원본 크기: 1254×1254
- 파생 파일:
  - `Content/Prototype/Textures/T_PaperClean_V2_D.uasset`
  - `Content/Prototype/Textures/T_PaperOld_V2_D.uasset`
- 적용: `Scripts/Prepare-AIArt.ps1`이 2×2 시트에서 두 칸을 잘라 내고,
  `Scripts/create_textured_materials.py`가 `M_PaperClean`, `M_PaperOld`
  머티리얼에 V2 텍스처를 연결합니다. 젖은 종이·접힌 종이는 쓰는 곳이 없어
  머티리얼은 2026-09-30에, 텍스처는 2026-10-07에 인쇄 아틀라스를 다시 구우면서
  뺐습니다.
- 이전 V1 시트(`SheetPaper.png`)는 종이가 아니라 새우 과자 봉지 그림이었습니다.
  2026-09-30에 파생 텍스처와 함께 지웠습니다.


### 「없는 층」 환경·인물·흔적·핵심 소품 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-10
- 보존 원본: `SheetMissingFloorEnvironmentReference.png`,
  `SheetListenerEntityAnatomyReference.png`, `TextureMissingFloorDryPlaster.png`,
  `SheetMissingFloorResidueMasks.png`, `SheetMissingFloorDistantCharacters.png`,
  `SheetMissingFloorHeroPropsReference.png`, `ListenerEntityFrontCutout.png`,
  `SheetListenerEntityCrawlPhases.png`
- SHA-256:
  - 환경 `041295A5CAC88B7180B58E8E0106DC0C62282B61FE48F9DFD2D3F6A912729AD8`
  - 인체 `0C327F322224173879F1D19872A4F79F5CE725295155BBB60C337295B50823D7`
  - 석고 `35D842AF7D9BE620E9CB22D10A8D60E2A2189CED72283B2EF848226C199DFDC3`
  - 흔적 `201B650D2B052F26F8AE8961D17A681C249721E99CF01862B2922F3817FDA4D7`
  - 인물 `0E8879B58588798184FCFC406348154E2A3AB33E5D88E26259A40DFC348633C1`
  - 소품 `DEB5620CBDAC8C0CCE6EC782613077A76DB6EFFCB4522E380E1B48E08869DC84`
  - 정면 인체 `80B4CDD471BD163E424E5291C0EDD03B4A0E9E9D376C4BD330FFF4FA47A50338`
  - 기어오기 4단계 `C8DAE7F12E5C047ED277BC556E4043F2052321359ED628CE534267C2F35CAD8A`
- 처리: `Prepare-AIArt.ps1`이 흔적·인물·동작 시트를 분리하고 마젠타/초록 키를
  알파로 변환한다. `generate_ai_pbr_maps.py`가 석고와 정면 인체 5장 각각의
  N/R/A를 만들며,
  `generate_meshes.py`는 인체와 네 핵심 소품을 실제 치수의 3D 메시로
  재구성한다. `create_textured_materials.py`가 PBR·masked 머티리얼을 만든다.
- 적용 경계: 환경 시트는 방향 기준, 건식 석고는 PBR, 흔적은 값 마스크,
  위층 사람과 근접 소품은 3D다. 위층 사람 정면 레이어는 3D 접지 셸을
  보존한 정면 LOD다. 1.6m에서 켜고 1.25m까지 히스테리시스로 유지하며,
  측면에서는 반드시 숨긴다.
  나머지 스프라이트는 원거리 접근 불가 인물만 허용한다.
- 배치·거리·LOD 합격표: `Docs/MISSING_FLOOR_ART_MATRIX.md`

### 발소리 표면·현관문 생성 기록

- 서비스: OpenAI 이미지 생성
- 생성일: 2026-08-14
- 보존 원본: `TextureVillaStairCheckerPlatePaintedSteel.png`,
  `TextureRooftopUrethaneWaterproofing.png`,
  `TextureApartmentEntranceDoorCharcoalSteel.png`
- 파생: 알베도 3장과 PBR 동반 채널 9장, 머티리얼 3종. 같이 만든 석고 파편 바닥·
  계량기 문자판·먹지는 게임이 쓰지 않아 2026-09-30에 지웠다
- 신규 파이프라인 단계: `Scripts/condition_ai_tiles.py`. ImageGen 스캔은
  타일이 될 수 없다 — 생성기는 구도를 만들고, 그 저주파 밝기 얼룩은 타일
  격자마다 반복되어 조명을 구운 것으로 읽힌다(`MISSING_FLOOR_ART_MATRIX.md`
  원칙 4가 금지하는 것). 이 단계가 채널별 flat-field로 얼룩과 색 캐스트를
  함께 지우고, 규칙 패턴은 주기를 찾아 정수배로 자른 뒤 좁은 크로스페이드로,
  확률적 표면은 넓은 크로스페이드로 이음매를 없앤다. **`generate_ai_pbr_maps.py`
  보다 먼저 돌아야 한다** — 노멀이 알베도에서 유도되므로 남은 얼룩은 가짜
  기하가 된다.
- 게인의 근거: 점묘 억제 프롬프트가 진짜 요철도 함께 눌러서 알베도 표준편차가
  1.86~3.78로 왔다(승인 에셋 대역 10~12). 노멀에 다이아몬드가 남지 않아
  `detail_gain`으로 되살렸고, 얼룩 판정은 절대 편차가 아니라 대비 대비
  편차로 잰다.
- 검증: 아트 계약(raw 56·scans 20·pbr_maps 80), `ART_TARGETED_BUILD PASS
  target=MissingFloor assets=71 uasset_audit=1`, V5 8지점 전부 밴드 안,
  `MISSINGFLOOR_GREYBOX PASS`, `Validate-Project.ps1` 전 계약 무회귀.
- 승인 경계: 세 바닥이 실제 플레이에서 **눈으로 구분되는지**는 사람의
  판단이다. 계약은 프레임이 깨지지 않았다는 것까지만 말한다.

### M0 1인칭 두드리기 손 생성 기록

- 서비스/모드: OpenAI 이미지 생성, `stylized-concept`
- 생성일: 2026-08-11
- 보존 원본: `Content/SourceArt/AI/SheetFirstPersonKnockPhases_v1.png`
- 투명 마스터: `Content/SourceArt/AI/SheetFirstPersonKnockPhases_v1_RGBA.png`
- 원본 SHA-256:
  `36C3E5BA1829C36D0B8CE967DFEF5719768E3AC02ABD444F088437F448DD58E1`
- 승인 v2 원본/투명 마스터:
  `Content/SourceArt/AI/SheetFirstPersonKnockPhases_v2.png`,
  `Content/SourceArt/AI/SheetFirstPersonKnockPhases_v2_RGBA.png`
- 승인 v2 SHA-256:
  `412D9173E7EE8AFD2270CF45008E3904AC0530DF2D0CDFCFEBCBC3A6DD9241E7`
- 파생: `Content/SourceArt/T_FPHandKnock0_D.png`부터
  `T_FPHandKnock3_D.png`, 런타임 `/Game/Prototype/Textures/T_FPHandKnock0_D`
  부터 `T_FPHandKnock3_D`
- 선택: v1 런타임 캡처에서 소매가 화면 안쪽 직선으로 끝나 v2 편집으로 같은
  손·네 포즈·세 땀을 유지한 채 소매를 각 셀 우하단 모서리까지 연장했다.
- 처리: ImageGen의 균일 초록 배경을 공식 `remove_chroma_key.py`의
  border auto-key·soft matte·despill·1px edge contract로 RGBA화했다.
  `Prepare-AIArt.ps1`이 2×2 시트를 투명 여백을 포함한 768px 네 장으로
  분리하고 알파를 보존한 제한적 2차 green despill을 적용한다. 이 여백은
  소매가 화면 안쪽의 사각 경계에서 잘리지 않게 타일 끝을 화면 밖으로 보낸다.
  `generate_surface_textures.py`는
  UI group·NoMip·Clamp·NeverStream으로 임포트한다.
- 적용 경계: 유효 노크의 준비·접촉·반동만 카메라 UI-space에서 알파
  블렌딩한다. 기존 3D/PBR 세계, 충돌, 조명과 접촉 그림자는 교체하지 않는다.
  흔들림 감소는 접촉 정지 프레임을 사용한다.

### M6.5 401호 메모 종이 생성 기록

- 서비스/모드: OpenAI 이미지 생성, `stylized-concept`, 입력 이미지 없음
- 생성일: 2026-08-12
- 보존 원본: `Content/SourceArt/AI/TextureCaptureMercyNotePaper_D.png`
- 원본 SHA-256:
  `FEC6D7DDF6611A8E355FDABDE6B1B4AD607ADCB66EF66FAB35238E4AED7FFB99`
- 파생: `Content/SourceArt/T_CaptureMercyNote_D.png`
- 적용 경계: 생성물은 종이 섬유·접힘·손때만 담당한다. 「소리를 줄여라. 걔는
  눈이 없어.」 문구는 `Create-SignTextures.ps1`이 시스템 한글 글꼴로 합성해
  철자와 명암 대비를 고정한다.

### 사용을 중단한 포획 이미지

2026-08-11에 만든 `SheetListenerCaptureEmbracePhases_v1`과 파생 텍스처
`T_FPCaptureEmbrace0_D`~`T_FPCaptureEmbrace3_D`는 현재 게임에서 쓰지 않는다.
포획 장면은 3D 캐릭터의 몸과 팔로 보여 준다. 코드와 다른 에셋에서 참조하지
않는 것을 확인하고 2026-09-22에 원본·투명본·파생 이미지·에셋 10개와 빌드
목록을 정리했다. 생성 당시 기록은 커밋 `b3da61a`의 이 문서에 남아 있다.

## 2026-08-11 없는 층 M5 공동 리빌 원본

- `Content/SourceArt/AI/SheetFinalCavityRemainsReference_v1.png`
  - 도구/모드: OpenAI 이미지 생성, `stylized-concept`
  - SHA-256: `950EA1404E6804C083F4EF060ABA7AE175EB70DAD9BE396333605E889C855297`
  - 용도: 건조한 부분 골격, 내려앉은 작업복, 방수포와 캐스터의 3D 비율·재질 참고.
    생성본의 피부·머리카락과 스튜디오 배경은 사용하지 않는다.
  - 런타임: 4개 Geometry Script 정적 메시로 재구성하며 원본 PNG를 카메라나
    재질에 직접 노출하지 않는다.
- `Content/SourceArt/AI/SheetMokHansooConfrontationReference_v1.png`
  - 도구/모드: OpenAI 이미지 생성, `stylized-concept`
  - SHA-256: `466FC1AF73CD8852E955022FA5D9FBE1F38A04F6623F318F966F0373FEBCF618`
  - 용도: 목한수의 평균 체형, 작업복, 두 손 석고보드 파지와 피로한 표정 참고.
  - 런타임: 작업복·머리/손·석고보드 3개 근접 3D 메시로 재구성한다. 기존
    `T_SpriteMok_D`는 12m 이상 접근 불가 원거리 규칙을 유지한다.
- `Content/SourceArt/AI/FinalCavityFrontBlend_v1.png`
  - 도구/모드: OpenAI 이미지 생성·편집, `game-asset`
  - SHA-256: `9C26AAC9D3160CBD73B3183A332BC822FA8B6A1B655D5B24A6D642E1952B6D11`
  - 용도: 절차 3D 셸에서 부족한 건조한 의복·골격의 정면 판독 정보.
  - 파생: `T_SpriteFinalCavity_{D,N,R,A}`와 `M_SpriteFinalCavity`. 105~360cm·
    정면 내적 0.68 초과에서만 보이며, 숨은 3D 셸의 실제 그림자를 유지한다.
- `Content/SourceArt/AI/MokHansooFinalFrontBlend_v1.png`
  - 도구/모드: OpenAI 이미지 생성, `game-asset`
  - SHA-256: `B2C6787D66E595F6A32BD6FD653060773097BF560CFE0EEDF0877EAB6FA6547C`
  - 용도: 목한수의 피로한 얼굴과 낡은 재킷을 근접 정면에서 판독하기 위한 보강.
  - 파생: `T_SpriteMokFinalUpper_{D,N,R,A}`와 `M_SpriteMokFinalUpper`. 세로
    31~39%에서 알파를 없애 실제 3D 석고보드·하체·접지·그림자를 보존한다.

네 원본 모두 프로젝트 제작 레퍼런스·파생 소스이며 외부 인물·브랜드·상표를
참조하지 않은 생성물이다. 최종 런타임 형상과 배치, 거리·각도·재질 선택은
프로젝트 코드가 소유한다. 생성·편집 이력은 작업 자료로 따로 보관한다.

## 2026-09-17 관리실 문구류

- `BoothStationeryStudy_20260917.png`: 알파의 근영사 장부 제품 사진과 STAEDTLER 노리스 연필 사진을 형태 참고로 사용한 OpenAI 이미지 생성물. 외부 사진은 제품 형태를 확인하는 데 쓰며 게임에 원본을 넣지 않는다.
- `ComplaintRubbing_20260917.png`: 글자 없는 흑연 문지름 질감. 실제 한글은 별도 마스크로 합성한다.
- 접수철의 손글씨는 나눔손글씨 펜체를 사용한다. [Google Fonts 원본](https://github.com/google/fonts/blob/main/ofl/nanumpenscript/METADATA.pb), 글꼴 파일과 SIL OFL 고지는 `Scripts/fonts/NanumPenScript/`에 보존한다. 글꼴을 수정하지 않았으며 게임에서는 구운 인쇄 이미지를 사용한다.

## 2026-09-17 로비 분전반

- `CircuitPanelReference_20260917.png`: LS EBS32Fb 제품 실물 사진을 구조 참고로 전달해 OpenAI 이미지 생성으로 만든 정면·사선·확대 시트다. 사진의 상표나 인증 표시는 모델에 옮기지 않았다.
- `CorridorCabinetReference_20260917.png`: KDM의 매입형 금속 함 사진과 로비 분전반 시트를 함께 참고해 만든 닫힌 함체 시트다. `SM_CorridorCircuitCabinet`의 문틈·힌지·잠금쇠와 매입 깊이에 사용했다. 한글 이름표는 `SM_CorridorCircuitPrint`로 분리했다.
- 참고한 판매 사진 주소는 아래 「생성 시안에 참고한 외부 자료」에 적었다. 판매 사진 원본은 배포 에셋에 포함하지 않는다.
- Blender에서 `SM_LobbyCircuitPanel`, `SM_CircuitToggle`, `SM_CircuitPanelPrints`로 제작했다. 한글 이름표는 `Scripts/build_circuit_prints.py`로 만들고 인쇄 UV만 보정했다.
- 전원 상태, 회전축, 그림자와 반사는 게임이 계산한다. 생성 참고 이미지를 분전반 앞면에 붙이지 않는다.

프로젝트 코드의 공개 라이선스는 저장소 소유자가 별도로 선택합니다. 선택 전까지
저작권 고지만으로 공개 사용 권한을 추정하지 않습니다.

## 2026-08-12 타이틀·엔딩 C 환경 키아트

- 도구/모드: OpenAI 이미지 생성, `stylized-concept`
- 보존 원본: `Content/SourceArt/AI/TitleBackgroundMissingFloor_v1.png`
- 원본 SHA-256:
  `4831357AA6439F9CF93CC3D5CC4664DDF8EB995D59759E1F319504246CD57D39`
- 파생: `Content/SourceArt/T_TitleBackground_D.png`, 1920×1080 RGBA
- 런타임: `/Game/UI/Textures/T_TitleBackground_D`, `TEXTUREGROUP_UI`,
  `NoMipmaps`, `Clamp`, `NeverStream`
- 권리/참조: 외부 작품·로고·실존 건물·인물을 입력하지 않은 환경 생성물이다.
  UI 글자와 브랜드는 포함하지 않는다.
- 적용 경계: 타이틀/타이틀에서 연 크레딧의 배경과 엔딩 C의 무브랜드 매물
  외관 크롭만 담당한다. 방 번호·매물명·후기는 네이티브 한글 UI가 소유한다.
  일시정지는 현재 월드 화면을 유지하고, 메뉴·포커스·현지화 문자는 C++ HUD가
  소유한다.

## 2026-08-18 한국 빌라 외벽 스터코

- 도구/모드: OpenAI 이미지 생성, `game-asset`
- 보존 원본: `Content/SourceArt/AI/TextureKoreanVillaStucco_v1.png`
- 원본 SHA-256:
  `474A8D005146B499FDB39CBAE62FC17F790EC71E9D833E4864A387DBA959BA57`
- 파생: `Content/SourceArt/T_KoreanVillaStucco_{D,N,R,A}.png`
- 런타임: `/Game/Prototype/Textures/T_KoreanVillaStucco_{D,N,R,A}`와
  `/Game/Prototype/Materials/M_VillaStucco_{X,Y}`
- 적용 경계: 생성물은 한글·상표·사물·조명·그림자가 없는 외벽 BaseColor
  원본만 담당한다. N/R/A와 월드 매핑은 재현 가능한 로컬 스크립트가 만들며,
  UE의 실제 광원과 Lumen이 최종 명암을 계산한다.

## 2026-09-28 옥상 밤 원경

- 도구/모드: OpenAI 이미지 생성(gpt-image), 배경 투명
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/SkylineNorth_20260928.png`
    `D38CB1F2756CBD7DAFFF73428D5FAE50B44C5D6C2EF3622A02E650093FA17941`
  - `Content/SourceArt/AI/SkylineEast_20260928.png`
    `869320E7CA90DED6E080C119D8985202B53A104665D9BCE8146ED4CDDDC0FF30`
  - `Content/SourceArt/AI/SkylineSouth_20260928.png`
    `2E5649EE54FDAA7C7DFAEB56FBE2C560B251EEEC65FC7E5C075B5CBCE546C44F`
  - `Content/SourceArt/AI/SkylineWest_20260928.png`
    `895E62F1809A7E6D805CC7613D9882903B42B5ACA2C15EB65ED0C36D311BA511`
- 파생: `Content/SourceArt/NightView/NightSkyline_D.png`(네 장을 북·동·남·서 순서로
  쌓은 1536×4096 RGBA 띠)와 `NightSkyline_M.png`(불빛 세기·창 문턱·종류 마스크).
  `Scripts/build_night_view_masks.py`가 만든다. 같은 스크립트가 2026-09-16 창밖 사진의
  마스크 `ApartmentNightVista_M.png`도 만든다
- 런타임: `/Game/Prototype/Textures/T_NightSkyline_{D,M}`, `T_ApartmentNightVista_M`,
  `/Game/Prototype/Materials/M_NightSkyline`, `M_NightSkyGlow`. 원경 텍스처는 재질이
  시선으로 좌표를 계산하므로 스트리밍하지 않는다
- 권리/참조: 참고 사진 없이 문장만으로 만든 가상의 동네다. 사람·차·읽을 수 있는
  글자·실존 상호가 없다
- 적용 경계: 옥상에서 보이는 접근할 수 없는 원경만 담당한다. 가까운 난간·물탱크·
  이웃 빌라는 3D 지오메트리이고, 창이 켜지고 꺼지는 시간은 게임이 정한다

## 2026-09-28 5층 옥탑 외벽 패널

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본: `Content/SourceArt/AI/AnnexSandwichPanel_20260928.png`
  `E6BAD9852811CB0F418EF3F7697EEEBAD37B3726AD604908ED871645DBBEA7DF`
- 파생: `Content/SourceArt/AnnexPanel/AnnexSandwichPanel_D.png`. `Scripts/build_annex_panel_texture.py`가
  위아래로도 이어지게 다듬는다
- 런타임: `/Game/Prototype/Textures/T_AnnexSandwichPanel_D`, `/Game/Prototype/Materials/M_AnnexPanel`
  (가로 200 cm·세로 120 cm 한 칸, 옥상 바닥 위 30 cm에 빗물 튄 때)
- 권리/참조: 참고 사진 없이 문장만으로 만든 가상의 도장 강판이다. 글자·상표가 없다
- 적용 경계: 5층 증축부 바깥 외피와 후레싱만 담당한다. 안쪽 석고와 문, 충돌은 기존 벽이
  그대로 맡는다

## 2026-09-28 골목 이웃 창 뒤의 방

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/RoomInteriorLamp_20260928.png`
    `941BDCEF303A40F048B67180EAABF86CB663F2655CD3E019DA77EB6128B78E07`
  - `Content/SourceArt/AI/RoomInteriorTv_20260928.png`
    `6B536D6625CD29107EC7221EEE397A15914AD6AC34B6C6716AB15D913466F323`
  - `Content/SourceArt/AI/RoomInteriorKitchen_20260928.png`
    `B6FA42275AAEF41CFF085FA8174773C6BD19DA75A1C794DCFD08694B0FA8615F`
  - `Content/SourceArt/AI/RoomInteriorStudy_20260928.png`
    `236BC45D2BCD92967789414C6F6920D89E9DFE5038ABDC538385A954CCF48040`
- 파생: `Content/SourceArt/RoomInterior/RoomInteriors_D.png`(2x2, 2048). `Scripts/build_room_interior_atlas.py`가 만든다
- 런타임: `/Game/Prototype/Textures/T_RoomInteriors_D`, `/Game/Prototype/Materials/M_RoomInterior`. 좌표를 재질이
  시선으로 계산하므로 스트리밍하지 않는다
- 권리/참조: 참고 사진 없이 문장만으로 만든 가상의 방이다. 사람·읽을 수 있는 글자·상표가 없다
- 적용 경계: 골목 이웃 건물의 창 여덟 개 뒤에서만 보인다. 들어갈 수 없는 방이고, 빌라 자기 앞면 창과
  403호·복도 창은 쓰지 않는다

## 2026-09-29 현관문 인쇄물과 공용부 때

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/DoorFlyerChinese_20260929.png`
    `3DA9E088D0707B9563A458F59E6AEE7F673B6ABF8A88114B7FA5E6C957CC71A0`
  - `Content/SourceArt/AI/DoorFlyerRealty_20260929.png`
    `D92907E3266A57C96F238432ABA9C7B9A54CEE972E68D7869CCA2F7783B331EE`
  - `Content/SourceArt/AI/DoorGasSticker_20260929.png`
    `958088E6E04E20D5AC29408274E93B1F1194506D102746AE30C541440E9F1F80`
  - `Content/SourceArt/AI/DoorKeySticker_20260929.png`
    `03631DCB257E061A29FCCDF25111398474C470C3DCF40CF5A6F12DE50CF8EE12`
  - `Content/SourceArt/AI/DoorNoFlyer_20260929.png`
    `026A68B29527CBBC4CE581645C5BE6E1060D0A7236E2C152ED5CE9B44A2F2B8C`
  - `Content/SourceArt/AI/GrimeCeiling_20260929.png`
    `0DFBAAC04449C36659B5334E8F9E7BA1D8990F33006A03BE46C0B25FA0EF6BD2`
  - `Content/SourceArt/AI/GrimeFloor_20260929.png`
    `5BAA3889E0326F74496BDA7DAA167A0E7FE780DDAA340B4251219BECA76B9846`
  - `Content/SourceArt/AI/GrimeWall_20260929.png`
    `856B3475A1ED036F3E48D2C96E24138E6D1D60FE8BFC61E3674BF30DA8ADB126`
- 파생: 현관문 인쇄물은 `Scripts/blender/build_door_prints.py`가 401호·402호 문마다
  한 장씩 모아 `SM_DoorPrints401`·`SM_DoorPrints402`와 구운 D/N/ORM을 만든다.
  때 셋은 `Scripts/build_grime_masks.py`가 잔점을 걷고 이음매 없이 다듬어
  `Content/SourceArt/Grime/*_M.png` → `T_WallGrime_M`·`T_FloorGrime_M`·`T_CeilingStain_M`이 된다
- 런타임: 인쇄물 메시는 그림자와 거리장 조명을 끄고 9m에서 컬링한다. 때는 공용부 벽·바닥·천장
  재질이 월드 좌표로 곱하는 회색 마스크라 드로우콜이 늘지 않는다
- 권리/참조: 상호·전화번호는 모두 가상이다. 번호는 국번이 0으로 시작해 실제로 걸리지 않는다.
  사람·실제 상표·읽을 수 없는 가짜 글자가 없다

## 2026-10-07 2·3층 방화문, 202호와 303호

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/FireDoorConcept_20261007.png`
    `7CA46A941EB833D52BDBCE14119C20AAB468695DEA8F1D3ED2AEEB8CFBDAD9E4`
  - `Content/SourceArt/AI/FireDoorSticker_20261007.png`
    `0515002D66A1E8D74FD1DF70EF1740DD37EF5C91BE6293F9C0B5003B9E9943DC`
  - `Content/SourceArt/AI/FireDoorWedge_20261007.png`
    `08BDE9CDF75E0D84F83792605836604ADBC4A2C5097CD332BDFF55D097E3E704`
  - `Content/SourceArt/AI/ExitSignFace_20261007.png`
    `F3489CF91B40691FE50DD7FBDD7AEA0D5A94CDCD14A8299FDD6D11BB1CCFA0B7`
  - `Content/SourceArt/AI/Door202Note_20261007.png`
    `2E15CC66371DA85DC502386C3560ACB95B3BD60208CAC9412CAC9A84D0BA4BF1`
  - `Content/SourceArt/AI/Doorbells202_20261007.png`
    `DE726CFC8039FBC5E6EE279B8D4AE017BE00CB2E3F42D8E4B1FC304F6670E96C`
  - `Content/SourceArt/AI/Door303Sign_20261007.png`
    `488C7E3197E81243AD18019A27642853A1DD3A38DE04A2B0A16653556DC5D109`
  - `Content/SourceArt/AI/DawnDeliveryBag_20261007.png`
    `C83A333B27F1CF415BCCC474A8F32330B6348205E4A0053EFA674371A1CE3F2B`
- 파생: 방화문 문짝·클로저 팔·고임목·피난구 유도등은 시안을 보고
  `Scripts/blender/build_stair_fire_door.py`가 모델링해 굽는다. 고임목 윗면과 보냉 가방 앞·옆면은
  `Scripts/rectify_concept_faces.py`가 시안 사진의 면을 원근 없이 펴서 `Content/SourceArt/UtilityPrints/`에
  남긴다(가방 윗면은 옆면 가운데 천을 잘라 쓴다). 스티커·쪽지·안내문·초인종은 인쇄면을 판에 붙여 굽는다
  (`Scripts/blender/build_neighbor_doors.py`)
- 런타임: 스티커는 문짝과 같이 돌고, 쪽지·안내문·초인종과 함께 그림자를 끈다. 보냉 가방은 그 시간에만
  보이고 그때만 충돌이 켜진다. 피난구 유도등은 발광 3으로 늘 켜져 있다
- 권리/참조: 실제 제품이나 상표를 본뜨지 않았다. 피난구 유도등은 녹색 바탕에 문으로 달려 나가는 사람을
  그린 흔한 모양이다. 글자는 받은 뒤 한 자씩 확인했다

## 2026-10-07 계단 센서등과 복도 소등 안내

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/StairSensorLightOff_20261007.png`
    `75338D34DEF84471540140454E4A298B1EFC9763B40B81F1690455C66436D95B`
  - `Content/SourceArt/AI/StairSensorLightLit_20261007.png`
    `BE659A65BEF193904DC9FC636AA7E7885D6DEDD11EA6585FECD9E5E65EF9A26C`
  - `Content/SourceArt/AI/NoticeLightsOut_20261007.png`
    `E2437E9AEE339B70BAF5658041D08999B33EE878485EA211CFA8625D3B3501D9`
- 파생: 센서등은 시안 두 장을 보고 `Scripts/blender/build_stair_sensor_light.py`가 밑판·확산 돔·
  감지 렌즈를 모델링해 D/N/ORM/E를 굽는다. 공지는 `Scripts/blender/build_notice_prints.py`가
  A4 판에 인쇄면을 붙이고 위쪽 테이프 두 장과 함께 1024로 굽는다
- 런타임: 센서등 넷은 계단탑 층 참 천장에 붙고, 꺼져 있을 때는 등 세기와 돔 발광이 0이다.
  공지는 그림자를 끄고 읽기 상자로만 판정한다
- 권리/참조: 실제 제품이나 상표를 본뜨지 않은 일반적인 원형 센서등이다. 공지의 글자는 게임 속
  관리실이 쓴 가상의 문장이고, 받은 뒤 한 자씩 확인했다

## 2026-10-07 403호 욕실

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/BathroomConcept_20261007.png`
    `35EEFC2A8EEB8064151EE0A3111E301C4CF8FC1ED820F161BEF83AE5D264B69C`
  - `Content/SourceArt/AI/BathroomWallTile_20261007.png`
    `EDCE045942F80DDDE1381574127ED2C09104ABF26B038066D9CF5F6167702814`
  - `Content/SourceArt/AI/BathroomFloorTile_20261007.png`
    `91949570ACD0E0C764C2AF01C460611F9DF969D32222C184654B329CE8D5E9C6`
  - `Content/SourceArt/AI/BathroomToilet_20261007.png`
    `69A991E788B11EEC0EC4B6834FB9A11E1B857788B59518B18169AA706C55BD6B`
  - `Content/SourceArt/AI/BathroomBasin_20261007.png`
    `882C762A46CFA3A786CD24840ED366A045F6517BBC26D8149B97C8AA15DA3B27`
  - `Content/SourceArt/AI/BathroomMirrorCabinet_20261007.png`
    `C52D9D1D7AAD0077CE1B364AC201E3A9AF21744E5F361A6A86D0684073F0CEA1`
  - `Content/SourceArt/AI/BathroomShower_20261007.png`
    `6046B685850A8C6C371C5B1F8532567C94954F0266116809E50EA21898D6298D`
  - `Content/SourceArt/AI/BathroomDoor_20261007.png`
    `708CBC755F359256342FD5FFE5BC74AF56B9F9FD4D447F99950BFE5E9B5753A3`
- 파생: 전경 시안은 배치와 색, 나머지 다섯 장은 비품마다의 형상 기준이다.
  `Scripts/blender/build_bathroom.py`가 비품 아홉 개와 배수구를 모델링해 D/N/ORM을 굽는다.
  타일 두 장은 줄눈 칸에 맞춰 잘라 1024로 줄이고(`Content/SourceArt/T_Bathroom{WallTile,FloorTile}_D.png`),
  `generate_ai_pbr_maps.py`가 노멀·거칠기·AO를 만든다. 이미 칸에 맞춰 잘랐으므로 이음매 찾기는 하지 않는다
- 런타임: 벽과 바닥은 씬이 월드 투영 재질로 깔아 블록 크기와 상관없이 타일 크기가 같다. 욕실 등은
  스위치를 켤 때만 켜진다
- 권리/참조: 실제 제품이나 상표를 본뜨지 않은 흔한 옛 빌라 욕실 비품이다. 글자와 로고가 없다

## 2026-10-07 옥상 철문, 5층 철문과 빗장

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/RooftopDoor_20261007.png`
    `CA09A96515AC87BDDE904D5FF84ABB7BA6F1A654AB8B93E58DFE44BD10551F35`
  - `Content/SourceArt/AI/AnnexDoorOutside_20261007.png`
    `BDDA1EB0825B268B1DB0A9ED9FF5EDE8118A748904E774A9E11C63DFD3C18574`
  - `Content/SourceArt/AI/DoorBarrelBolt_20261007.png`
    `101F6A3C0F5289D312F6B8998BDA1BD2AD02BF736CB4F518D9C7EC103DA5ED96`
  - `Content/SourceArt/AI/RooftopDoorSign_20261007.png`
    `E112F1E3DFB2001BEB27BC207DC882C1F7C0E5781F00E75030B84CBD3B4846C9`
- 파생: `Scripts/blender/build_rooftop_doors.py`가 시안 셋을 보고 두 문짝과 빗장 세 부품을 모델링해 D/N/ORM을
  굽는다. 칠은 시안 가운데에서 잰 짙은 회녹색이고, 비 맞는 면의 바랜 칠·빗물 자국·표찰 자국은 그 면에 붙인
  바깥 칠 재질에만 있다. 안내판은 인쇄면을 판에 붙여 굽는다
- 런타임: 두 문짝은 AIGSwingDoor 저작 문짝으로 달리고 충돌은 문짝 판 하나다. 안내판은 문짝과 같이 돌며
  그림자를 끈다. 빗장 몸통과 막대는 문짝에 붙어 돌고, 받이쇠는 씬이 문설주 옆면에 둔다
- 권리/참조: 실제 제품이나 상표를 본뜨지 않은 흔한 옛 빌라 철문과 빗장이다. 안내판 글자는 받은 뒤 한 자씩
  확인했다

## 2026-10-07 303호 쪽지

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/Note303First_20261007.png`
    `8903EAA406A7A788AF823DBF7DDD663E63FC0CE41FECF485DD3560B56D82D464`
  - `Content/SourceArt/AI/Note303Second_20261007.png`
    `F53D249C2EDBAF340D18C37A0E8CC652B4422A85B3DCD41D107C5B561BDB4D81`
  - `Content/SourceArt/AI/Note303Third_20261007.png`
    `FF264700F4CE91729A71135B6174C4DA87AA8DF346BB772E0F4FD115D47CFEF4`
  - `Content/SourceArt/AI/Note303Last_20261007.png`
    `196393D257AF76EADDF89CFE2DD8F4F599392DBFEA483636D42897337C92FB09`
- 파생: `Scripts/blender/build_notes303.py`가 쪽지마다 판을 만들어 앞면에 원본을 그대로 붙이고 투명 테이프를
  더해 굽는다. 찢은 공책 종이는 원본에서 종이가 시작하는 높이를 열마다 읽어 그 선대로 판을 잘랐다
- 런타임: 쪽지는 403호 문짝 회전축에 붙은 읽기 쪽지 액터라 문과 같이 돈다. 충돌과 그림자는 없고, 읽기는
  종이 크기의 상자로 받는다
- 권리/참조: 실제 사람의 글씨를 본뜨지 않은 손글씨와 장식 없는 인쇄면이다. 글자는 받은 뒤 한 자씩 확인했다

## 2026-10-08 계단의 303호

- 도구/모드: OpenAI 이미지 생성(gpt-image), TRELLIS.2
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/Neighbor303Front_20261008.png`
    `2E9B5E80FE85D64D1317F2574CE99A39943B54C70085CE83EC6F7F20E02592D7`
- 파생: 마스크를 쓴 안과 맨얼굴 안을 같은 차림으로 뽑아 마스크 쪽을 골랐다. TRELLIS.2(1024, 시드 56)로 뽑은
  형상을 `rig_walker.py --profile resident --height 160 --yaw 90 --cage 0.012`로 다듬어 리깅했다. 시안에 없던
  가방 뒷면을 생성기가 회색과 남색으로 지어내서 `--tint-box`로 등 뒤 상자만 굽기 전에 검게 했다
- 런타임: AIGStairNeighbor가 계단 길 위로 옮기며 Idle·Walk를 튼다. 충돌은 플레이어 몸만 막는 캡슐 하나다
- 권리/참조: 특정 인물을 본뜨지 않은 가상의 30대 간호사다. 옷과 가방에 글자와 로고가 없다

## 2026-10-08 어둑시니 몸

- 도구/모드: OpenAI 이미지 생성(gpt-image), TRELLIS.2
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/EoduksiniClay_20261008.png`
    `9E4CBB89EC3521118D0FA85EB3E1C44F89B3615B21E2179A8299824F0D02006E`
- 파생: 같은 생김새를 회색 점토 원형과 숯빛 몸 두 안으로 뽑아 형태가 또렷한 점토 쪽을 골랐다. TRELLIS.2(1024,
  시드 56)로 뽑은 형상을 `rig_eoduksini.py`(키 200 cm, yaw 90, 허리 1.08 m)로 다듬어 뼈 넷을 달았다. 굽기 전에
  점토색을 M_PlasticDark 밝기의 젖은 검정으로 낮추고 거칠기를 0.32~0.40으로 옮겼다
- 런타임: AIGShadowFigure가 UPoseableMeshComponent로 띄워 허리 뼈를 숙이고 팔을 늘어뜨린다. 충돌은 없고, 숙인
  머리가 컬링되지 않게 경계 상자를 2.8배로 잡는다
- 권리/참조: 한국 민담의 어둑시니를 바탕으로 지은 가상의 존재다. 특정 작품의 괴물을 본뜨지 않았고 글자와 로고가 없다

## 2026-10-08 에필로그 「403호 문」

- 도구/모드: 게임 안 렌더(UE 5.8 에디터 -game, Scalability 3, TSR 100%, 1024×1536). 생성 그림이 아니다
- 보존 원본과 SHA-256:
  - `Content/SourceArt/T_EpilogueDoorNote_D.png`
    `114E5E8BC0F11EE2016B6C56D74014D9D336566E96B39215081222B6B1B20057`
- 파생: `Run-EpilogueDoorStill.ps1`이 낮 장면 검사(`-IGEpilogueDoorStill`)를 띄워 303호 쪽지 셋을 숨기고
  SM_Note303Last를 문짝에 붙인 뒤, 따로 세운 카메라(가로 화각 50도)로 복도에서 문을 찍는다. HUD·몸·손전등은 뺀다.
  같은 비례로 LANCZOS 축소만 했다. `Import-EndingStills.ps1`이 UI 텍스처(밉 없음, 스트리밍 안 함)로 반입한다
- 런타임: 에필로그 HUD가 원본 비례로 판을 그리고 머리글·본문·각주를 얹는다. 월드에 놓이지 않는다
- 권리/참조: 프로젝트 안의 메시와 텍스처만 찍혔다. 문 위 호수 표찰은 화면 밖이고, 쪽지와 통닭집 자석의 글씨는
  화면 크기에서 읽히지 않는다

## 2026-10-12 현장 확인의 경찰관

- 도구/모드: OpenAI 이미지 생성(gpt-image), TRELLIS.2
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/PolicePatrolFront_20261012.png`
    `5F07E9072F8024161BE1AEE8E225F86EB53DB87B52917E052DD1771B7FB3BB39`
- 파생: 처음에는 팔을 25도 벌린 안을 뽑았는데, 손이 엉덩이 가까이 와서 TRELLIS가 팔 안쪽과 옆구리 사이를
  얇은 면으로 메웠고 벽을 두드리려고 팔을 들면 그 면이 손에서 허리까지 늘어났다. 팔을 40도 벌린 A자 자세로
  다시 뽑아 TRELLIS.2(1024, 시드 56)로 형상을 만들고 `rig_walker.py --profile officer`로 리깅했다. 서 있고 걸을
  때는 벌린 팔을 허벅지 옆으로 모은다. 노크(66프레임, 주먹이 22·30·38프레임에 벽에 닿는다)와 귀 대기(60프레임)는
  한 번씩 튼다
- 런타임: AIGSiteCheckVisit가 옥상 계단 길 위로 옮기며 Idle·Walk를 틀고, 5층 가운데 칸 앞에서 Knock·Listen을
  튼다. 충돌은 플레이어 몸만 막는 캡슐 하나다
- 권리/참조: 특정 인물을 본뜨지 않은 가상의 30대 순찰 경찰관이다. 제복과 조끼, 모자에 글자와 숫자가 없다

## 2026-10-12 문 밖 손님의 종이 몸

- 도구/모드: OpenAI 이미지 생성(gpt-image), TRELLIS.2
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/PaperGuestFront_20261012.png`
    `7ED0CB52EA66AFBC414C3FE4D059BC5C3963E5C97067684AF622DCF962A1A421`
- 파생: 정면 안과 4분의 3 각도 안을 같이 뽑아 정면 쪽을 골랐다. TRELLIS.2(1024, 시드 56)로 뽑은 형상을
  `rig_eoduksini.py --keep-color`로 다듬어 뼈 넷(root·spine·arm_l·arm_r)을 달았다. 어둑시니와 달리 종이 색을
  살리고 거칠기만 무광(0.72 이상)으로 올렸다
- 런타임: AIGShadowFigure가 종이 몸으로 띄워 허리를 숙이고, 얼굴 자리에 광고 자석 메시를 1.8배로 붙인다. 몸을
  못 불러오면 예전 종이 낱장 몸으로 돌아간다
- 권리/참조: 한국 아파트 현관문에 쌓이는 전단과 자석, 안내문을 겹친 가상의 존재다. 종이의 인쇄는 읽히지 않는
  색 덩어리와 그림 기호다

## 2026-10-12 서일영의 녹음기

- 도구/모드: OpenAI 이미지 생성(gpt-image), Blender 5.2 절차 모델링
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/SeoVoiceRecorder_20261012.png`
    `360049F919248D5EC00241CE17495BF924CE8F2C10EF0EBB4DA25144E9AC1F7E`
- 파생: 시안은 형태와 색 참고로만 쓰고 텍스처로는 쓰지 않았다. `build_seo_recorder.py`가 몸통(11 x 3.8 x 1.5 cm),
  액정, 녹음 버튼, 회색 버튼 3개, 스피커 그릴, 납작하게 눌린 손목끈을 만들고 512px D/N/ORM으로 굽는다. 석고 가루는
  위를 향한 면에만 2~3 cm 크기의 부드러운 얼룩으로 올리고, 스피커 구멍은 2.6 mm 간격 점 격자로 굽는다.
  얇은 판에 준 베벨이 두께의 절반을 넘으면 면이 뒤집혀 AO가 0으로 구워져서 베벨 폭을 줄였다. 삼각형 1,572개, 머티리얼 1개
- 런타임: AIGSeoRecorder가 5층 첫 판재 더미 남쪽 끝 받침목 사이에 눕혀 둔다. 그림자와 디스턴스 필드 조명은 끄고
  12 m 안에서만 렌더링한다. 줍기 판정은 판재 밖으로 나온 끝과 끈을 덮는 박스로 따로 둔다
- 권리/참조: 특정 제품을 따라 만들지 않은 흔한 소형 녹음기다. 몸통에 글자나 상표가 없다

## 2026-10-15 덧댄 것 다시 짓기

- 도구/모드: OpenAI 이미지 생성(gpt-image), TRELLIS.2, Blender 5.2 절차 모델링
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/LiningTurnaround_20261015.png`
    `F90426244C7A18F3AA5E97105110B674F3DEC8F9C0A025D212EB4FFC4262292A`
  - `Content/SourceArt/Generated/LiningBody/source-body.png`
    `B7A2763CA49108FDB42C658B82F4A86BE57D73A1EAA3DFD1A887AA95275A19F5`
- 파생: 10월 13일 판은 흡음판 상자에 납작한 철판 다리를 붙인 꼴이라 벽 자재와 겹쳐 보였다. 전체 모습 시안(정면·옆·
  4분의 3·위)을 다시 뽑고, 다리 없이 몸통만 그린 시안을 따로 뽑아 TRELLIS.2(1024, 시드 56)로 형상을 만들었다.
  `rig_lining.py`가 그 형상을 몸 치수(80 × 120 × 40 cm)에 맞춰 2만 삼각형 껍데기로 줄이고, 생성기가 방수막에
  섞은 금속성은 걷어 내 철골에만 남긴다. 다리 길이와 마디(80·78 cm)는 5층에서 편 몸에 맞춰져 있어 그대로 두고,
  윗마디와 아랫마디를 방수막 자루로 감고 테이프로 묶었다. 옆구리에서 윗마디까지 막을 물갈퀴처럼 잇고, 패드는
  위아래를 막으로 쌌다. 껍데기 색은 고밀도 형상에서, 다리와 패드는 10월 13일 타일 셋에서 한 장의 아틀라스로
  굽는다. 삼각형 29,724개, 뼈 14개(게임이 놓는 것은 root를 뺀 13개)
- 소리: `Lining_Peel`·`Lining_Creak_0~2`·`Lining_Plant_0~2`·`Lining_Press`·`Lining_FrameCatch`·`Lining_Drag_0~1`은
  위 CC0 팩(rubberduck 「100 CC0 SFX」 2·wood-metal, Kenney 「Impact Sounds」, Owlish Media)을
  `curate_cc0_audio.py`로 잘라 겹쳤다. 원본 파일은 `Content/SourceArt/Audio/manifest.json`에 적혀 있다
- 런타임: AIGLiningEntity가 UPoseableMeshComponent로 띄운다. 메시에는 충돌이 없고, 플레이어 몸은 몸통 상자와
  다리 마디마다 붙인 캡슐이 막는다
- 권리/참조: 은폐 공사에 쓰는 흔한 자재(계란판 방음재, 아스팔트 방수막, 아연도금 철골, 실리콘)를 엮은 가상의
  존재다. 특정 작품의 괴물을 본뜨지 않았고 얼굴·눈·이빨이 없다. 자재에 글자와 상표가 없다

## 2026-10-19 덧댄 것 다리·패드 다듬기

- 도구/모드: OpenAI 이미지 생성(gpt-image, 참조 이미지로 `LiningTurnaround_20261015.png`), Blender 5.2 절차 모델링
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/LiningLegPadSheet_20261019.png`
    `C00F75D7E10902080BAFAA88B5CEC137C9687C18D77490021B7901746DF4DFED`
  - `Content/SourceArt/AI/LiningStepInSitu_20261019.png`
    `EB7DF58C1544170D5B01A78F3002452CFD23794F41A31EC8EFAD4CBD4FBD1CC3`
- 파생: 10월 15일 몸을 실제 조명에서 보니 다리는 테이프로 마디 진 검은 원통, 패드는 위아래를 막으로 싼 납작한
  사각이라 어둠 속에서 로봇 팔이나 청소기 흡입구처럼 읽혔다. 다리 하나와 패드만 그린 부품 시안과 걷는 순간의
  시안을 새로 뽑았다. `rig_lining.py`가 마디마다 막을 한쪽으로 뭉치게 감은 자루(비스듬한 접힘 선, 감아 겹친 턱,
  밀려 뭉친 띠)를 짓고, 찢긴 틈과 감은 끝에서 방음재가 비어져 나오게 했다. 철골은 무릎·발목 마디의 볼트와
  끝만 드러난다. 패드는 뜯어 뭉친 계란판 방음재 덩어리 셋(짚는 면은 평평하게 눌림)에 몸 쪽 절반만 덮은 찢긴
  막과 끊긴 실리콘 토막이다. 다리 막은 몸통 막보다 타일을 잘게(0.45 m) 깔아 긴 반사 띠가 생기지 않게 했다.
  몸통 껍데기는 1만 7천 삼각형으로 줄여 전체가 44,772개다(LOD 넷은 반입 때 만든다). 뼈 26개
- 움직임: 뼈를 열둘 더했다. 몸 사분면 살(`mass_*`)은 등뼈 철골과 엉덩이 받침에서 멀수록 이 뼈를 따르고,
  물갈퀴 가운데(`web_*`)와 패드 막의 몸 쪽 끝(`skin_*`)도 따로 움직인다. 게임(AIGLiningEntity)이 용수철로
  놓는다. 짚을 때마다 살이 처졌다 자리 잡고, 패드는 바깥 가장자리를 축으로 몸 쪽부터 들리며 그동안 막 끝이
  짚었던 면에 남아 늘어났다가 놓인다
- 충돌: 다리 캡슐 반지름을 8 cm에서 11 cm로 늘렸다(막 자루 겉면이 뼈 줄에서 떨어진 거리의 가운데가 10.5 cm,
  manifest의 `collision_reference`). 패드 덩어리마다 짚은 면에 붙은 납작한 상자를 더했고, 몸판 상자는 눌린
  몸과 처진 살을 따라간다
- 권리/참조: 10월 15일과 같다. 자재에 글자와 상표가 없고 얼굴·눈·이빨이 없다

## 2026-10-19 덧댄 것 막 판과 철골 띠로 다시 짓기

- 도구/모드: Codex 내장 이미지 생성(10월 19일 검토 시안), Blender 5.2 절차 모델링
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/LiningFoldedSheets_20261019.png`
    `FCBD5E82C43D535AFC4C49EB0FE0569872EE75F1E386D695F7AC87061243235B`
- 파생: 오전에 다듬은 몸도 검토에서 다리는 로봇 팔, 발은 청소기 머리 같다는 말을 들었고, 몸통과 막이 한 덩어리로
  딱딱하게 움직였다. 고쳐 짓다가 Blender에서 다시 보니 다리가 고른 굵기의 매끈한 자루였고, 발목에서 자루 끝이
  열린 채 발 위에 얹혀 호스 끝처럼 읽혔다. 검토 시안(큰 막 판이 접혀 덮인 낮은 몸, 안쪽의 눌린 철골, 면에 눌려
  퍼진 발)을 따르되 다리 길이와 관절 자리는 게임 동작에 맞춘 그대로 두고, 시안에서 관절이 안 보이게 가린 곳은
  따르지 않았다. `rig_lining.py`가 몸통 위에 큰 막 판 셋을 겹쳐 덮어 둘레 밖으로 처지게 하고, 다리 마디마다 막
  바로 안쪽에 눌린 ㄷ자 띠 셋과 비스듬한 버팀 띠 셋을 짓는다. 그 위를 막 판 셋이 틈을 두고 감고, 위에 걸친 판
  하나가 마디 가운데에서 아래로 처진다. 판마다 접힘이 한둘 이상이고 굵기가 울퉁불퉁하며, 무릎 쪽 끝은 철골
  쪽으로 오므렸다. 아랫마디 판은 발목에서 끝 마디를 따라 꺾여 발 위로 흘러내린다. 둥근 관절·볼트·경첩은
  없앴다. 발은 짚는 면에 눌린 방음재 덩어리 둘을 막이 덮어 짚는 면까지 흘러내린 꼴이고, 몸 쪽 막 끝은
  웨이트를 넓게 섞어 떨어질 때 판이 길게 늘어난다. 막은 무광 숯색, 철골은 둔한 아연도금, 실리콘은 굳은
  회색이다. 삼각형 51,980개, 뼈 30개
- 움직임: 몸 둘레로 처진 막에 뼈 넷(`skirt_*`)을 더했다. 게임이 용수철로 놓아 들려 있으면 처지고, 틈을 누를
  때는 면을 따라 바깥으로 퍼진다. 몸판 크기를 키워 펼침을 흉내 내던 것은 없앴다. 눌릴 때 두께만 준다
- 충돌: 다리 캡슐 반지름 12 cm(뼈 줄에서 막 겉면까지 가운데 10.9 cm, 4분의 3 13.6 cm, manifest의
  `collision_reference`), 발 상자 반치수 33 × 30 × 5.5 cm
- 권리/참조: 시안은 프로젝트에서 뽑았고 자재에 글자·상표가 없다. 얼굴·눈·입이 없다

## 2026-11-03 퇴거 요구서와 옥상 보수 안내

- 도구/모드: OpenAI 이미지 생성(gpt-image)
- 보존 원본과 SHA-256:
  - `Content/SourceArt/AI/NoticeEviction_20261103.png`
    `E643418B3970068CC6B7839878F89BC337DE2D609719BF92137AA5724EAC0C7F`
  - `Content/SourceArt/AI/NoticeRoofRepair_20261103.png`
    `1957BD71F6F000A8F7CEC054B1A3D46A8C7225A8C89CCB707FEFC750DB2692FD`
- 파생: 가운데 정렬과 공문식 왼쪽 정렬 두 장을 뽑아 가운데 정렬을 골랐다. 원본 바탕이 순백(255)이라
  `Scripts/blender/build_notice_prints.py`가 재질에서 막 뽑은 복사용지 밝기(242, 241, 237)를 곱한 뒤
  소등 안내와 같은 A4 판과 위쪽 테이프 두 장으로 1024에 굽는다. 보수 안내도 가운데 정렬과 날짜를 크게
  앞세운 배치 두 장을 뽑아 날짜 쪽을 골랐고, 같은 밝기를 곱해 같은 판으로 굽는다
- 런타임: 셋째 낮 4층 엘리베이터 옆 복도 벽에 붙는다. 그림자와 디스턴스 필드를 끄고, 겨누기는 증거
  액터가 메시 경계로 세운 상자가 받는다. 보수 안내는 그 엘리베이터 쪽 옆에 감독의 컴포넌트로 붙어
  요구서와 같이 나타나고 숨으며, 충돌과 읽기가 없다
- 권리/참조: 글자는 게임 속 관리인이 쓴 가상의 문장(설정집 §8 3-9의 사유와 기한)이고, 받은 뒤 한 자씩
  확인했다. 날짜 2025. 7. 28.은 계약서 잔금일(7월 25일)에 입주해 센 셋째 낮이다. 보수 안내의 7월 29일(화)
  오전 7시는 그다음 날이고, 글자는 관리실이 쓴 가상의 공지다

## 생성 시안에 참고한 외부 자료

생성 시안을 만들 때 형태·재질·비례를 확인하려고 본 외부 사진과 문서다. 사진과 문서는 게임과 저장소에
넣지 않았고, 상표·인증 표시·문구는 옮기지 않았다. 생성에 쓴 프롬프트와 도구 기록은 작업 자료로 따로
보관한다.

| 생성 원본 | 참고한 외부 자료 |
|---|---|
| `ApartmentNightVista_20260916.png` | https://mediahub.seoul.go.kr/archives/2003713 |
| `../Labels/Store/RetailPackagingBack.png`, `NarinContinuity_20260915.png` | https://nongshimmall.com/product/포테토칩-오리지널60g20/2551/ |
| `Bedding_20260917` | https://d2xjmi1k71iy2m.cloudfront.net/dairyfarm/id/images/560/1356026_PE953267_S5.jpg<br>https://www.ikea.com/kr/ko/images/products/pilspinnare-pillow-high-side-back-sleeper__1300769_pe937182_s5.jpg<br>https://www.ikea.com/kr/ko/p/aengslilja-duvet-cover-and-pillowcase-blue-grey-00592790/ |
| `BoothPrompts_20260917` | https://staedtler.co.kr/product/noris-120-%EB%85%B8%EB%A6%AC%EC%8A%A4-%EC%97%B0%ED%95%84-120/<br>https://staedtler.co.kr/wp-content/uploads/2021/08/120_Upcycled_Wood_Web_Single_product_Einzelprodukt.jpg<br>https://www.alpha.co.kr/image/product/137700/137700_350.jpg<br>https://www.alpha.co.kr/product/productView.do?productCode=137700&PS_IDX= |
| `BoothPump_20260916` | https://cms.media.wilo.com/dcidocpfinder/wilo557525/6855427/wilo557525.pdf<br>https://wpump.co.kr/product/pb-600ma%ED%95%98%ED%96%A5%EC%8B%9D/472/<br>https://wpump.co.kr/web/product/big/202104/2f0d9547a19ba1e0797afecc1455cf20.jpg |
| `CircuitPanelReference_20260917.png` | https://gs181215.cafe24.com/product/ls%EC%9D%BC%EB%A0%89%ED%8A%B8%EB%A6%AD-ebs32fb-30a-30ma-ce%EC%9D%B8%EC%A6%9D-%EB%B6%84%EC%A0%84%EB%B0%98%EC%9A%A9%EB%88%84%EC%A0%84%EC%B0%A8%EB%8B%A8%EA%B8%B0/27171/<br>https://gs181215.cafe24.com/web/product/big/202510/da887a37de0668eb4880fb6cb2275f31.jpg |
| `CorridorCabinetReference_20260917.png` | https://www.kdmsteel.com/es/caja-electrica-empotrada/<br>https://www.kdmsteel.com/wp-content/uploads/2019/08/Recessed-enclosure-with-reinforced-door.png |
| `DetailMaterials_20260916` | https://gdimg.gmarket.co.kr/1954558316/still/400?ver=1606198714<br>https://global.gmarket.co.kr/item?goodsCode=1954558316<br>https://img.danuri.io/catalog-image/046/812/009/c2d012ed1646425eab3b68f86e2516f4.jpg?shrink=500:500&_v=20260916080519<br>https://m.ftscrt.com/food/e711be2a-a45c-458e-bc93-5ac00c17e61f_lg_sq.jpg<br>https://m.gundalin.com/product/일반-석고보드/126/<br>https://m.gundalin.com/web/product/big/202204/2dbeeb961bb9f2abb192fef55e6d9d18.png<br>https://prod.danawa.com/info/?pcode=9812046<br>https://www.fatsecret.kr/칼로리-영양소/cu/참치마요-삼각김밥/1개<br>https://www.paintstins.com/sale-41373209-1-gallon-white-paint-tin-cans-round-container-4-liter-package-metal-cans.html |
| `DoorMagnet_20260916.png` | https://24print.co.kr/shop/shopdetail.html?branduid=86&mcode=002&scode=&search=&sort=view&type=X&xcode=018<br>https://dsp114.com/mlangprintauto/msticker/<br>https://m.wowpress.co.kr/ordr/prod/dets?ProdNo=40093 |
| `EntranceCamera_20260916` | https://daewha.net/product/코맥스-drc-4y/117/<br>https://daewha.net/web/product/big/202304/5cc52013ac8913346a057c8b35737dd9.jpg |
| `EntryReference_20260917` | https://multimedia.3m.com/mws/media/2208839O/3m-psd-pdf.pdf<br>https://www.kocom.com/product/view.php?c_no=17&p_no=17<br>https://www.sionmart.co.kr/goods/goods_view.php?goodsNo=1000000053 |
| `ExtinguisherReference_20260916.png` | https://m.damoda.kr/data/editor/b10c2e18735388b8091b04809beecb271020211.jpg<br>https://m.damoda.kr/goods/view_contents?no=6500&zoom=1 |
| `FireAlarmReference_20260916.png` | https://www.gfs.co.kr/lib/download.asp?AttachFile=%2Fupload%2Fattachbase%2FCompanyBrochure%28KOR%29_2012.07.11.pdf |
| `HouseholdMaterials_20260917` | https://file.app.ikea.cn/cn/en/images/products/utsadd-pet-bowl-metal__1534416_pe1016150_s5.jpg<br>https://www.ikea.com/de/en/p/utsadd-pet-bowl-metal-40638833/<br>https://www.muji.us/cdn/shop/files/4548076410195_01_org_700x.jpg?v=1771531703<br>https://www.muji.us/cdn/shop/files/4548076410195_02_org_700x.jpg?v=1771531702 |
| `HouseholdStudy_20260917` | https://www.lge.co.kr/kr/story/user-guide/images/air-conditioners-install-guide/condenser05-pc.png<br>https://www.lge.co.kr/kr/story/user-guide/images/air-conditioners-install-guide/general-plumbing02.png<br>https://www.lge.co.kr/kr/story/user-guide/images/air-conditioners-install-guide/slide-outdoor01.png<br>https://www.muji.us/cdn/shop/files/4548076410195_01_org_700x.jpg?v=1771531703<br>https://www.muji.us/cdn/shop/files/4548076410195_02_org_700x.jpg?v=1771531702<br>https://www.muji.us/cdn/shop/files/4548076410195_06_org_700x.jpg?v=1771531702 |
| `KoreanBrick_20260916.png` | https://www.ebrick.co.kr/editor/summernote/upload/image/2021/03/18/9635c33213a24ffdbbd595c0ebe39f60.jpg<br>https://www.ebrick.co.kr/file/onsale/36208b9c034c49b2ace9f5253899b440.jpg<br>https://www.ebrick.co.kr/product/s_list_detail.do?idx=42 |
| `LandingFixtures_20260915` | https://baleunmoongori.com/product/빌라-우체통-다세대-실버-고급-우편함/997/<br>https://baleunmoongori.com/web/product/big/202009/b6aae174a4d3c4f3da31c692f39eecd4.jpg<br>https://cdn.imweb.me/thumbnail/20250212/b257afaf98ce4.png<br>https://cdn.thescoop.co.kr/news/photo/202006/39879_55151_33.jpg<br>https://h-pedia.com/shop_view/?idx=173<br>https://www.thescoop.co.kr/news/articleView.html?idxno=39879 |
| `LandingPaint_20260915.png` | https://ambientcg.com/view?id=Plaster004<br>https://www.thescoop.co.kr/news/articleView.html?idxno=39879 |
| `NeighborMemo_20260916.png` | https://economist.co.kr/article/view/ecn202502190001 |
| `PrintReviewPrompts_20260916` | https://unsplash.com/photos/a-group-of-hand-prints-on-a-wall-8LzW2EliVk8<br>https://www.howardpianoindustries.com/piano-tuning-hammer/ |
| `PumpPanelReference_20260916.png` | https://hanilpump.kr/product/wld-10-오배수컨트롤판넬2펌프/4534/ |
| `RentalNotice_20260916.png` | https://economist.co.kr/article/view/ecn202502190001 |
| `RoofUtility_20260916` | https://imbp.co.kr/bbs/board.php?bo_table=notice&wr_id=293<br>https://imbp.co.kr/bbs/board.php?bo_table=notice&wr_id=383<br>https://so-handel.de/a124-2024.html<br>https://www.materiel-elevage-online.fr/28208-tole-larmee-epaisseur-5-7mm-acier-lamine-a-chaud.html |
| `ShippingLabel_20260917.png` | https://www.korea.kr/news/reporterView.do?newsId=148934239<br>https://www.korea.kr/newsWeb/resources/attaches/2024.09/23/3%2835%29.jpg |
| `SpatialMaterials_20260915` | https://ilshinstone.co.kr/other/44<br>https://www.jumpoline.com/_jumpo/jumpo_view.asp?webjofrsid=594134<br>https://www.muji.com.hk/en/product/4548076410232 |
| `UtilityFixtures_20260915` | https://blog.daara.co.kr/sell_view.html?bc=21&cid=samjung&key=&no=53377&page=1&search=&url=%2Findex.html<br>https://img.lxhausys.com/2024/content/files/202508211101/HIMACS%202025%20Reference%20Book.pdf<br>https://smartcontentcenter.tistory.com/1297<br>https://thomson.tistory.com/1233<br>https://www.hanwhavision.com/ko/products/video-recorder/dvr/dvr-ch4/srd-440/<br>https://www.hanwhavision.com/mea/products/product-details/smt-1931 |
| `WindowReference_20260916.png` | https://www.coupang.com/vp/products/6753753342 |
| `WitnessPropsStudy_20260917.png` | https://museumoflitter.org/cigarette-butt-litter/<br>https://printingkorea.net/front/productlist.php?code=005004<br>https://www.elizabethrichards.com.au/products/a4-wooden-clipboard |
| `WorkVestFinish_20260917` | https://multimedia.3m.com/mws/media/2208839O/3m-psd-pdf.pdf |
