#pragma once

#include "CoreMinimal.h"
#include "Interaction/IGInteractableActor.h"
#include "IGReadableNote.generated.h"

class AIGReadableNote;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FIGNoteReadSignature,
	AIGReadableNote*, Note,
	bool, bOpened);

/** 폰 화면에서 넘겨 보는 글 한 장. 앱 이름 아래 줄, 제목, 본문(마지막 줄은 글쓴이·댓글 수 같은 상태 줄). */
struct FIGPhonePage
{
	FText Subtitle;
	FText Title;
	TArray<FText> BodyLines;
};

/**
 * 플레이어가 멈춰 서서 읽을 수 있는 종이 한 장. 엘리베이터 문에 붙은 관리 공지,
 * 냉장고에 붙은 메모, 찢어진 장부 쪽지 같은 것이다.
 *
 * 이야기는 쪽지가 전한다. 이 게임에서는 아무것도 입으로 설명하지 않으므로,
 * 플레이어가 알게 되는 건 전부 보거나 읽은 것이다.
 *
 * 읽으면 HUD가 그리는 전체 화면 패널이 열린다. 뒤에서 월드는 계속 돌아가는데, 그게 요점이다.
 * 어두운 복도에서 종이에 얼굴을 박고 서 있는 상황이다.
 */
UCLASS(Blueprintable)
class INDIEGAME_API AIGReadableNote : public AIGInteractableActor
{
	GENERATED_BODY()

public:
	AIGReadableNote();

	/** 읽는 소품의 실물을 만든다. 제본된 장부는 접촉 그림자를 켤 수 있다. */
	void ConfigurePrototypeVisuals(
		UStaticMesh* CubeMesh,
		UMaterialInterface* PaperMaterial,
		const FVector& PaperSize,
		bool bCastPresentationShadow = false);

	/** 문단 사이의 빈 줄은 보존하고, 화면 폭에 따른 줄바꿈은 읽기 화면이 맡는다. */
	void SetNoteText(const FText& InTitle, TArray<FText> InBodyLines);

	/**
	 * 보이는 것은 옆의 소품(구운 인쇄물, 보관함)이 맡고 이 판은 조준만 받는다. 감춰도 충돌은
	 * 남아 조준 트레이스가 걸린다.
	 */
	void HidePresentation();

	/** 종이 대신 어두운 스마트폰 알림 화면을 쓴다. */
	void SetPhoneNotificationPresentation();

	/** 폰 화면에서 첫 장(이 쪽지의 제목과 본문) 뒤로 넘겨 볼 글. 바뀌면 읽기 화면을 다시 짠다. */
	void SetExtraPhonePages(TArray<FIGPhonePage> InPages) { ExtraPhonePages = MoveTemp(InPages); ++PresentationRevision; }
	const TArray<FIGPhonePage>& GetExtraPhonePages() const { return ExtraPhonePages; }

	/** 현장에 놓인 인쇄 원본을 먼저 보여 주고, 다음 장에서 본문을 읽는다. */
	void SetReadingArtwork(UTexture2D* Texture) { ReadingArtwork = Texture; ++PresentationRevision; }
	UTexture2D* GetReadingArtwork() const { return ReadingArtwork; }
	uint32 GetPresentationRevision() const { return PresentationRevision; }

	/** Sets the prompt shown before it has been read (e.g. "공지 읽기"). */
	void SetInteractionPrompt(const FText& InPrompt) { OpenPrompt = InPrompt; }

	UFUNCTION(BlueprintPure, Category = "Note")
	bool IsOpen() const { return bOpen; }
	/** 이번 실행에서 한 번이라도 펼쳐 읽었는가. */
	bool HasEverBeenRead() const { return bEverRead; }

	UFUNCTION(BlueprintPure, Category = "Note")
	const FText& GetTitle() const { return NoteTitle; }

	UFUNCTION(BlueprintPure, Category = "Note")
	const TArray<FText>& GetBodyLines() const { return NoteBodyLines; }

	UFUNCTION(BlueprintPure, Category = "Note|Phone")
	bool UsesPhoneNotificationPresentation() const
	{
		return bUsesPhoneNotificationPresentation;
	}

	/** 패널을 닫는다. 플레이어가 닫으면 HUD가 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "Note")
	void Close();

	/**
	 * 손에 든 종이의 소리. 펼 때는 위층 사람도 듣는 소리이고, 내려놓을 때는 더 작고
	 * 짧다. 플레이어가 직접 펴고 덮는 자리에서만 부른다 — Close()는 암전과 장면
	 * 전환에서도 강제로 불리므로 그 안에 넣으면 컷 밑에서 종이가 운다.
	 */
	void PlayHandlingSound(bool bOpening, float VolumeScale = 1.0f) const;

	/** 읽는 중에 쪽이 실제로 넘어갔다. 펼 때처럼 종이가 울고 위층 사람도 듣는다(§5.1). */
	void NotifyPageTurned(AActor* Reader) const;

	/**
	 * 지금 읽고 있는 쪽지(있다면). 한 번에 하나만 열 수 있어서 약한 포인터 하나로 충분하다.
	 * HUD와 쪽지가 서로를 알 필요 없이 HUD가 쪽지를 찾을 수 있다.
	 */
	static AIGReadableNote* GetOpenNote();

	/** 패널이 열리면(true) 닫히면(false) 브로드캐스트한다. */
	UPROPERTY(BlueprintAssignable, Category = "Note|Events")
	FIGNoteReadSignature OnReadStateChanged;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual void CompleteInteraction_Implementation(const FIGInteractionContext& Context) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Note|Components")
	TObjectPtr<UStaticMeshComponent> PaperMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Note")
	FText NoteTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Note")
	TArray<FText> NoteBodyLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Note")
	FText OpenPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Note|Phone")
	bool bUsesPhoneNotificationPresentation = false;

private:
	UPROPERTY()
	TObjectPtr<UTexture2D> ReadingArtwork;
	uint32 PresentationRevision = 0;
	TArray<FIGPhonePage> ExtraPhonePages;
	static TWeakObjectPtr<AIGReadableNote> OpenNote;

	bool bOpen = false;
	bool bEverRead = false;
};
