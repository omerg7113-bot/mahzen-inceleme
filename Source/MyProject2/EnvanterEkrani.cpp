#include "EnvanterEkrani.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/CameraComponent.h"
#include "CanSistemi.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ElBileseni.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EtkilesimSunucu.h"
#include "FenerPili.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GorevSistemi.h"
#include "KarakolDava.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "MahzenArayuz.h"
#include "MahzenAyar.h"
#include "MahzenHarita.h"
#include "OyunSonu.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnvanter, Log, All);

namespace
{
	TWeakObjectPtr<UEnvanterEkrani> GAktif;

	constexpr int32 SayfaOdalar = 4;
	constexpr int32 SayfaCanta = 0;
	constexpr int32 GrupEsya = 0, GrupLanet = 1, GrupAnahtar = 2;

	// Siyaha yakın sıcak zemin, kemik yazı. Amber = şimdi yapılabilecek iş / seçim; diğer durum renkleri HaritaEkrani'nda (PlanRengi).
	FLinearColor Srgb(uint8 R, uint8 G, uint8 B) { return FLinearColor::FromSRGBColor(FColor(R, G, B)); }
	const FLinearColor GZemin = Srgb(0x0b, 0x09, 0x08);
	const FLinearColor GPanel = Srgb(0x12, 0x0f, 0x0e);
	const FLinearColor GCerceve = Srgb(0x33, 0x2a, 0x24);
	const FLinearColor GKemik = Srgb(0xe9, 0xe1, 0xd3);
	const FLinearColor GSonuk = Srgb(0xa6, 0x9c, 0x8f);
	const FLinearColor GAmber = Srgb(0xe9, 0xb2, 0x4c);
	const FLinearColor GAmberZemin = Srgb(0x2c, 0x21, 0x10);
	const FLinearColor GKan = Srgb(0xc0, 0x30, 0x2a);
	const FLinearColor GSatirUzeri = Srgb(0x1d, 0x18, 0x16);
	const FLinearColor GSeffaf(0.f, 0.f, 0.f, 0.f);

	// Yazı boyutları: başlık / satır / açıklama
	constexpr int32 FBuyuk = 30, FNormal = 19, FKucuk = 15;

	TAutoConsoleVariable<int32> CVarTestEnvanter(TEXT("mahzen.test.envanterdoldur"), 0, TEXT("1: envanter acilinca cantaya rastgele anahtar ve lanet koyar (bir kez)."));
	TAutoConsoleVariable<int32> CVarKullanilan(TEXT("mahzen.EnvanterKullanilan"), 0, TEXT("1: kapisini acmis anahtarlar da listelenir."));

	FString StrOku(const UObject* Nesne, const TCHAR* Ad)
	{
		const FStrProperty* P = Nesne ? FindFProperty<FStrProperty>(Nesne->GetClass(), Ad) : nullptr;
		return P ? P->GetPropertyValue_InContainer(Nesne) : FString();
	}

	bool BoolOku(const UObject* Nesne, const TCHAR* Ad)
	{
		const FBoolProperty* P = Nesne ? FindFProperty<FBoolProperty>(Nesne->GetClass(), Ad) : nullptr;
		return P && P->GetPropertyValue_InContainer(Nesne);
	}

	FSlateBrush KutuFirca(const FLinearColor& Dolgu, float Yaricap, const FLinearColor& Cizgi = GSeffaf, float Kalinlik = 0.f)
	{
		FSlateBrush B;
		B.DrawAs = ESlateBrushDrawType::RoundedBox;
		B.TintColor = FSlateColor(Dolgu);
		B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		B.OutlineSettings.CornerRadii = FVector4(Yaricap, Yaricap, Yaricap, Yaricap);
		B.OutlineSettings.Color = FSlateColor(Cizgi);
		B.OutlineSettings.Width = Kalinlik;
		return B;
	}

	FSlateBrush SatirFircasi(bool bSecili, bool bUzerinde)
	{
		return bSecili ? KutuFirca(GAmberZemin, 4.f, GAmber, 1.5f) : KutuFirca(bUzerinde ? GSatirUzeri : GSeffaf, 4.f);
	}

	/** "1. Kat Yatak odası anahtarı" -> kat 1, "Yatak Odası". Kat öneki yoksa kat 0. */
	FString OdaAdi(const FString& Ham, int32& Kat)
	{
		FString S = Ham;
		Kat = 0;
		if (S.Len() > 7 && FChar::IsDigit(S[0]) && S.Mid(1, 6) == TEXT(". Kat "))
		{
			Kat = S[0] - TEXT('0');
			S = S.Mid(7);
		}
		S.RemoveFromEnd(TEXT(" mührü"));
		S.RemoveFromEnd(TEXT(" anahtarı"));
		return S;
	}

	/** Türkçe alfabe sırası: ç, ğ, ı, ö, ş, ü kendi harfinin hemen ardından gelir. */
	FString SiraAnahtari(const FString& Kimlik)
	{
		FString R;
		for (const TCHAR C : Kimlik)
		{
			switch (static_cast<uint32>(C))
			{
			case 0xE7: R += TEXT("c~"); break;
			case 0x11F: R += TEXT("g~"); break;
			case 0x131: R += TEXT("h~"); break;
			case 0xF6: R += TEXT("o~"); break;
			case 0x15F: R += TEXT("s~"); break;
			case 0xFC: R += TEXT("u~"); break;
			default: R.AppendChar(C); break;
			}
		}
		return R;
	}

	int32 CakmakGazi(const FString& Ad)
	{
		int32 I = INDEX_NONE;
		return Ad.FindChar(TEXT('('), I) ? FMath::Clamp(FCString::Atoi(*Ad.Mid(I + 1)), 0, 4) : 4;
	}

	/** Bu kapının askılığında asılı (henüz yanmayan) lanet var mı. */
	bool LanetAskida(const AActor* Kapi)
	{
		TArray<AActor*> Askilar, Asili;
		Kapi->GetAttachedActors(Askilar);
		for (const AActor* A : Askilar)
		{
			if (!A || !A->ActorHasTag(TEXT("LanetAskilik"))) { continue; }
			A->GetAttachedActors(Asili);
			for (const AActor* B : Asili)
			{
				if (B && B->ActorHasTag(TEXT("LanetAsiliBuhurdan")) && !B->ActorHasTag(TEXT("LanetYanik"))) { return true; }
			}
		}
		return false;
	}

	EEnvanterSimge SarfSimgesi(int32 Sarf)
	{
		return Sarf == 1 ? EEnvanterSimge::Cakmak : Sarf == 2 ? EEnvanterSimge::Gaz : Sarf == 3 ? EEnvanterSimge::Pil : EEnvanterSimge::Siringa;
	}

	FString Tus(const TCHAR* Eylem) { return UMahzenAyar::TusHarfi(FName(Eylem)); }

	template <typename TSlot> TSlot* Doldur(TSlot* S) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); return S; }
}

int32 UOdaSimgesi::NativePaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Kirpma, FSlateWindowElementList& Cikti,
	int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const
{
	const int32 K = Super::NativePaint(Args, Geo, Kirpma, Cikti, Katman, Stil, bEtkin);
	const FVector2D B = Geo.GetLocalSize();
	EnvanterSimgeCiz(Cikti, K + 1, Geo, B * 0.5, static_cast<float>(FMath::Min(B.X, B.Y)), Simge, Renk);
	return K + 1;
}

// ===================== yaşam döngüsü =====================

void UEnvanterEkrani::NativeConstruct()
{
	Super::NativeConstruct();

	GAktif = this;
	AcilmaZamani = FPlatformTime::Seconds();
	Sayfa = SayfaOdalar;
	SeciliEsya = 0;
	BirakmaOncesiSayi = -1;

	Kur();

	APawn* Pawn = GetOwningPlayerPawn();
	if (CVarTestEnvanter.GetValueOnGameThread() != 0 && Pawn && !Pawn->Tags.Contains(FName(TEXT("TestEnvanter"))))
	{
		if (FArrayProperty* Dizi = UEtkilesimSunucu::CantaOzelligi(Pawn))
		{
			Pawn->Tags.Add(FName(TEXT("TestEnvanter")));
			OdalariOku({});
			const FStrProperty* Ic = CastField<FStrProperty>(Dizi->Inner);
			FScriptArrayHelper Y(Dizi, Dizi->ContainerPtrToValuePtr<void>(Pawn));
			for (const FOda& O : Odalar)
			{
				if (FMath::FRand() < 0.4f) { Ic->SetPropertyValue(Y.GetRawPtr(Y.AddValue()), O.AnahtarAdi); }
				if (FMath::FRand() < 0.4f) { Ic->SetPropertyValue(Y.GetRawPtr(Y.AddValue()), O.LanetAdi); }
			}
		}
	}

	// Oyuncunun katıyla açılır; sıradaki adım bu kattaysa o oda seçili gelir.
	OyuncuKati = 1;
	const UMahzenHaritaAltSistemi* H = GetWorld() ? GetWorld()->GetSubsystem<UMahzenHaritaAltSistemi>() : nullptr;
	if (Pawn && H && H->GetKatZ().Num() > 1)
	{
		const TArray<float>& Z = H->GetKatZ();
		OyuncuKati = FMath::Abs(Pawn->GetActorLocation().Z - Z[1]) < FMath::Abs(Pawn->GetActorLocation().Z - Z[0]) ? 2 : 1;
	}
	Kat = OyuncuKati;
	SeciliOda.Reset();
	Yenile(true);
	const FOda* Hedef = OdaBul(AdimOdasi);
	if (Hedef && Hedef->Kat == Kat) { OdaSec(AdimOdasi); }

	ImlecAyarla(true);

	// Sol el çantaya uzanır (kalçanın önü, aşağı-sol).
	if (const UCameraComponent* Kam = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr)
	{
		const FVector Nokta = Kam->GetComponentLocation() + Kam->GetForwardVector() * 24.f - Kam->GetRightVector() * 15.f - FVector(0.f, 0.f, 30.f);
		UElBileseni::ElUzat(Pawn, FBox(Nokta - FVector(5.f), Nokta + FVector(5.f)), EElPozu::Al, 0.55f);
	}

	FTSTicker::GetCoreTicker().RemoveTicker(TikTutamaci);
	TikTutamaci = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UEnvanterEkrani::Tikla), 0.25f);
}

void UEnvanterEkrani::RemoveFromParent()
{
	if (!bKapatmaIzni && FPlatformTime::Seconds() - AcilmaZamani < 0.35)
	{
		return;
	}
	ImlecAyarla(false);
	Super::RemoveFromParent();
}

bool UEnvanterEkrani::Kapat()
{
	UEnvanterEkrani* E = Aktif();
	if (!E)
	{
		return false;
	}

	E->bKapatmaIzni = true;
	E->RemoveFromParent();

	// Blueprint tarafı: giriş kipini oyuna döndür, kapanma sesini çal; açık-mı bayrağını sıfırla.
	if (APlayerController* PC = E->GetOwningPlayer())
	{
		if (const FBoolProperty* Acik = FindFProperty<FBoolProperty>(PC->GetClass(), TEXT("EnvanterAcikMi")))
		{
			Acik->SetPropertyValue_InContainer(PC, false);
		}
		if (UFunction* Kapandi = PC->FindFunction(TEXT("EnvanterKapandi")))
		{
			PC->ProcessEvent(Kapandi, nullptr);
		}
	}
	return true;
}

void UEnvanterEkrani::NativeDestruct()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TikTutamaci);
	if (GAktif.Get() == this)
	{
		GAktif.Reset();
	}
	Super::NativeDestruct();
}

void UEnvanterEkrani::ImlecAyarla(bool bAc)
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || UMahzenArayuz::DuraklatmaAcikMi() || UOyunSonu::Aktif())
	{
		return;   // bu ekranlar imleci kendileri yönetir
	}
	if (bAc)
	{
		bImlecBizde = true;
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI Mod;   // klavye oyunda kalır: sekme, seçim ve kapatma tuşları TusYonlendirici'den gelir
		Mod.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mod.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mod);
	}
	else if (bImlecBizde)
	{
		bImlecBizde = false;
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
}

bool UEnvanterEkrani::Tikla(float DeltaTime)
{
	if (!IsValid(this))
	{
		return false;
	}
	if (IsInViewport())
	{
		const APlayerController* PC = GetOwningPlayer();
		if (PC && !PC->bShowMouseCursor) { ImlecAyarla(true); }   // Blueprint açılışta imleci kapatabiliyor
		Yenile(false);
	}
	return true;
}

UEnvanterEkrani* UEnvanterEkrani::Aktif()
{
	UEnvanterEkrani* E = GAktif.Get();
	return (E && IsValid(E) && E->IsInViewport()) ? E : nullptr;
}

FString UEnvanterEkrani::SatirDokumu()
{
	const UEnvanterEkrani* E = Aktif();
	if (!E) { return TEXT("kapali"); }
	FString S = FString::Printf(TEXT("sayfa=%d |"), E->Sayfa);
	if (E->Sayfa == SayfaOdalar)
	{
		for (const FOda& O : E->Odalar) { S += FString::Printf(TEXT(" <%d. Kat %s:A%d:L%d>"), O.Kat, *O.Plan.Ad, O.AnahtarDurum, O.LanetDurum); }
	}
	else
	{
		for (int32 i = 0; i < E->Esyalar.Num(); ++i) { S += FString::Printf(TEXT(" <%s*%d>%s"), *E->Esyalar[i].Ad, E->Esyalar[i].Adet, i == E->SeciliEsya ? TEXT("!") : TEXT("")); }
	}
	return S;
}

int32 UEnvanterEkrani::SarfTuru(const FString& Ad)
{
	if (Ad.Contains(TEXT("mühr"), ESearchCase::IgnoreCase)) { return 0; }
	if (Ad.Contains(TEXT("panzehir"), ESearchCase::IgnoreCase)) { return 4; }
	if (Ad.Contains(TEXT("pil"), ESearchCase::IgnoreCase) && Ad.Contains(TEXT("fener"), ESearchCase::IgnoreCase)) { return 3; }
	if (Ad.Contains(TEXT("akmak"), ESearchCase::IgnoreCase))
	{
		return Ad.Contains(TEXT("gaz"), ESearchCase::IgnoreCase) ? 2 : 1;
	}
	return 0;
}

const UEnvanterEkrani::FOda* UEnvanterEkrani::OdaBul(const FString& Kimlik) const
{
	return Kimlik.IsEmpty() ? nullptr : Odalar.FindByPredicate([&](const FOda& O) { return O.Plan.Kimlik == Kimlik; });
}

// ===================== durum okuma =====================

void UEnvanterEkrani::OdalariOku(const TArray<FString>& Canta)
{
	Odalar.Reset();
	UWorld* Dunya = GetWorld();
	if (!Dunya) { return; }

	for (TActorIterator<AActor> It(Dunya); It; ++It)
	{
		if (!It->GetClass()->GetName().StartsWith(TEXT("bp_kap"))) { continue; }
		const FString Lanet = StrOku(*It, TEXT("GerekliMuhurAdi"));
		if (Lanet.IsEmpty()) { continue; }   // giriş / koridor kapısı: lanetlenecek oda değil
		const FString Kimlik = UKatPlaniWidget::OdaKimligi(Lanet);
		FOda* O = Odalar.FindByPredicate([&](const FOda& X) { return X.Plan.Kimlik == Kimlik; });
		if (!O)
		{
			O = &Odalar.AddDefaulted_GetRef();
			O->Plan.Kimlik = Kimlik;
			O->Plan.Ad = OdaAdi(Lanet, O->Kat);
			O->Kat = O->Kat == 2 ? 2 : 1;
			O->LanetAdi = Lanet;
			O->AnahtarAdi = StrOku(*It, TEXT("gerekenanahtar"));
			O->AnahtarDurum = Canta.Contains(O->AnahtarAdi) ? 1 : 0;
			O->LanetDurum = Canta.Contains(Lanet) ? 1 : 0;
		}
		if (BoolOku(*It, TEXT("bKilidiAcildi"))) { O->AnahtarDurum = 2; }
		if (BoolOku(*It, TEXT("bMuhurlenmis"))) { O->LanetDurum = 2; }
		O->bAskida |= LanetAskida(*It);
	}

	// co-op: arkadaşının çantasındaki anahtar / lanet
	const APawn* Ben = GetOwningPlayerPawn();
	for (TActorIterator<APawn> It(Dunya); It; ++It)
	{
		const APlayerState* PS = It->GetPlayerState();
		if (*It == Ben || !PS || PS->IsABot()) { continue; }
		const TArray<FString> Onun = UEtkilesimSunucu::CantaOku(*It);
		for (FOda& O : Odalar)
		{
			if (Onun.Contains(O.AnahtarAdi)) { O.AnahtarKimde = PS->GetPlayerName().Left(14); }
			if (Onun.Contains(O.LanetAdi)) { O.LanetKimde = PS->GetPlayerName().Left(14); }
		}
	}

	for (FOda& O : Odalar)
	{
		FPlanOda& P = O.Plan;
		const bool bAcik = O.AnahtarDurum == 2;
		if (O.LanetDurum == 2) { P.Durum = EPlanDurum::Lanetli; P.Kisa = TEXT("lanetli"); O.Durum = TEXT("Lanetlendi, işin bitti"); }
		else if (O.bAskida) { P.Durum = EPlanDurum::Yapilacak; P.Kisa = TEXT("laneti yak"); O.Durum = TEXT("Lanet askıda, yakılmayı bekliyor"); }
		else if (O.AnahtarDurum == 1) { P.Durum = EPlanDurum::Yapilacak; P.Kisa = TEXT("kapıyı aç"); O.Durum = O.LanetDurum == 1 ? TEXT("Anahtarı ve laneti sende") : TEXT("Anahtarı sende, kapıyı aç"); }
		else if (O.LanetDurum == 1) { P.Durum = EPlanDurum::Yapilacak; P.Kisa = TEXT("laneti as"); O.Durum = bAcik ? TEXT("Laneti sende, as ve yak") : TEXT("Laneti sende, oda aranmadı"); }
		else
		{
			P.Durum = bAcik ? EPlanDurum::Acik : EPlanDurum::Kilitli;
			P.Kisa = bAcik ? TEXT("açık") : TEXT("kilitli");
			O.Durum = !O.LanetKimde.IsEmpty() ? FString(TEXT("Laneti arkadaşında"))
				: bAcik ? FString(TEXT("Açık, laneti bulunmadı"))
				: !O.AnahtarKimde.IsEmpty() ? FString(TEXT("Anahtarı arkadaşında"))
				: FString(TEXT("Kilitli"));
		}
	}
	Odalar.Sort([](const FOda& A, const FOda& B) { return A.Kat != B.Kat ? A.Kat < B.Kat : SiraAnahtari(A.Plan.Kimlik) < SiraAnahtari(B.Plan.Kimlik); });
}

void UEnvanterEkrani::EsyalariOku(const TArray<FString>& Canta)
{
	const FString Onceki = Sayfa == SayfaCanta && Esyalar.IsValidIndex(SeciliEsya) ? Esyalar[SeciliEsya].Ad : FString();
	Esyalar.Reset();
	GizliAnahtar = 0;
	Gaz = 0;
	bCakmakVar = bGazVar = false;

	for (const FString& Ad : Canta)
	{
		const int32 Sarf = SarfTuru(Ad);
		if (Sarf == 1) { bCakmakVar = true; Gaz += CakmakGazi(Ad); }
		if (Sarf == 2) { bGazVar = true; }
		if (Sarf > 0)
		{
			if (FEsya* Var = Esyalar.FindByPredicate([&](const FEsya& X) { return X.Ad == Ad; })) { ++Var->Adet; continue; }
		}

		FEsya E;
		E.Ad = Ad;
		E.Sarf = Sarf;
		if (Sarf > 0)
		{
			E.Gosterim = Sarf == 1 ? TEXT("Çakmak") : Sarf == 2 ? TEXT("Çakmak Gazı") : Sarf == 3 ? TEXT("Fener Pili") : TEXT("Panzehir");
			E.Alt = Sarf == 1 ? FString::Printf(TEXT("Gaz %d / 4"), CakmakGazi(Ad)) : Sarf == 2 ? TEXT("Çakmağı doldurur") : Sarf == 3 ? TEXT("Feneri doldurur") : TEXT("Canını yeniler");
		}
		else
		{
			E.Grup = Ad.Contains(TEXT("mühr")) ? GrupLanet : GrupAnahtar;
			const FOda* O = Odalar.FindByPredicate([&](const FOda& X) { return X.LanetAdi == Ad || X.AnahtarAdi == Ad; });
			if (O)
			{
				if (E.Grup == GrupAnahtar && O->AnahtarDurum == 2 && CVarKullanilan.GetValueOnGameThread() == 0) { ++GizliAnahtar; continue; }
				E.OdaKimligi = O->Plan.Kimlik;
				E.Kat = O->Kat;
				E.Gosterim = O->Plan.Ad + (E.Grup == GrupLanet ? TEXT(" laneti") : TEXT(" anahtarı"));
			}
			else
			{
				E.Gosterim = OdaAdi(Ad, E.Kat) + (E.Grup == GrupLanet ? TEXT(" laneti") : TEXT(" anahtarı"));
				if (E.Gosterim.Len() > 0) { E.Gosterim[0] = FChar::ToUpper(E.Gosterim[0]); }
			}
			E.Alt = E.Kat > 0 ? FString::Printf(TEXT("%d. kat"), E.Kat) : FString(TEXT("Koridor kapısı"));
		}
		Esyalar.Add(MoveTemp(E));
	}
	Esyalar.StableSort([](const FEsya& A, const FEsya& B)
	{
		if (A.Grup != B.Grup) { return A.Grup < B.Grup; }
		if (A.Sarf != B.Sarf) { return A.Sarf < B.Sarf; }
		return A.Kat != B.Kat ? A.Kat < B.Kat : A.Gosterim < B.Gosterim;
	});

	// liste değişse de aynı eşya seçili kalsın
	const int32 Yer = Onceki.IsEmpty() ? INDEX_NONE : Esyalar.IndexOfByPredicate([&](const FEsya& X) { return X.Ad == Onceki; });
	SeciliEsya = Yer != INDEX_NONE ? Yer : FMath::Clamp(SeciliEsya, 0, FMath::Max(0, Esyalar.Num() - 1));
}

/**
 * Oyuncunun şu an yapabileceği en iyi iş. Önce kendi katı, sonra: askıdaki laneti yak > açılmış odanın lanetini as > eldeki anahtarla aç.
 * Hiç açılmamış odanın laneti en sonda: yanınca oda kapanır, içindeki anahtar ve lanetler içeride kalır.
 */
void UEnvanterEkrani::SiradakiAdim()
{
	const FOda* En = nullptr;
	int32 EnPuan = 0;
	int32 Lanetli = 0, Acik = 0;
	for (const FOda& O : Odalar)
	{
		Lanetli += O.LanetDurum == 2 ? 1 : 0;
		Acik += O.Plan.Durum == EPlanDurum::Acik ? 1 : 0;
		if (O.Plan.Durum != EPlanDurum::Yapilacak) { continue; }
		const bool bYakma = O.bAskida || O.AnahtarDurum != 1;
		if (bYakma && Gaz == 0) { continue; }
		const int32 Oncelik = O.bAskida ? 4 : O.AnahtarDurum == 2 ? 3 : O.AnahtarDurum == 1 ? 2 : 1;
		const int32 Puan = Oncelik + (Oncelik > 1 && O.Kat == OyuncuKati ? 10 : 0);
		if (Puan > EnPuan) { EnPuan = Puan; En = &O; }
	}
	AdimOdasi = En ? En->Plan.Kimlik : FString();
	if (const AKarakolDava* Dv = AKarakolDava::Bul(GetWorld()))
	{
		Adim = Dv->Sayi(EKarTur::Kaset) == 0 ? TEXT("Açık odalardaki çekmecelere, masalara ve raflara bak. Bir kaset bul.")
			: Dv->Sayi(EKarTur::Esya) < 4 ? TEXT("Kasetleri Kamera odasında izle. Kayıttaki saat, o odanın anahtar dolabındaki şifresidir.")
			: !Dv->BavulKapali() ? TEXT("Kızın dört eşyasını Giriş'teki bavula koy ve bavulu kapat.")
			: Dv->Sayi(EKarTur::Not) < 5 ? TEXT("Kızın sakladığı notların hepsini bul.")
			: Dv->Sayi(EKarTur::Kagit) < 4 ? TEXT("Yırtık kâğıdın kalan parçalarını bul.")
			: !Dv->Alindi(EKarTur::ArabaAnahtari, 0) ? TEXT("Araba anahtarı Memur odasında.") : TEXT("Garaja in ve arabaya bin.");
		return;
	}

	const bool bLanetHazir = Odalar.ContainsByPredicate([](const FOda& O) { return O.bAskida || O.LanetDurum == 1; });
	if (En)
	{
		const FString Yer = FString::Printf(TEXT("%s (%d. kat)"), *En->Plan.Ad, En->Kat);
		Adim = En->bAskida ? Yer + TEXT(": lanet askıda bekliyor, çakmakla yak.")
			: En->AnahtarDurum == 1 ? Yer + TEXT(": anahtarı sende, kapıyı aç ve içini ara.")
			: En->AnahtarDurum == 0 ? Yer + TEXT(": laneti sende ama oda aranmadı. Yakmadan önce anahtarını bul.")
			: Yer + TEXT(": lanetini kapının dışındaki askılığa as, sonra çakmakla yak.");
	}
	else if (Odalar.Num() > 0 && Lanetli == Odalar.Num()) { Adim = TEXT("Bütün odalar lanetlendi."); }
	else if (bLanetHazir && bCakmakVar && bGazVar) { Adim = TEXT("Çakmağın boş. ÇANTA sekmesinde Çakmak Gazı'nı seçip kullan."); }
	else if (bLanetHazir) { Adim = bCakmakVar ? TEXT("Lanet hazır ama çakmağın boş: çakmak gazı ara.") : TEXT("Lanet hazır ama çakmağın yok: gazlı bir çakmak ara."); }
	else if (Acik > 0) { Adim = TEXT("Koridorları ve açık odaları ara: yeni anahtar ve lanet bul."); }
	else { Adim = TEXT("Koridorları ara: ilk oda anahtarını bul."); }
}

// ===================== parçalar =====================

UTextBlock* UEnvanterEkrani::Yazi(const FString& Metin, int32 Boyut, const FLinearColor& Renk, bool bKalin, bool bSar) const
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetFont(FCoreStyle::GetDefaultFontStyle(bKalin ? "Bold" : "Regular", Boyut));
	T->SetText(FText::FromString(Metin));
	T->SetColorAndOpacity(FSlateColor(Renk));
	T->SetAutoWrapText(bSar);
	return T;
}

UTextBlock* UEnvanterEkrani::Baslik(const FString& Metin, int32 Boyut) const
{
	UTextBlock* T = Yazi(Metin, Boyut, GKemik, true);
	if (BaslikFontu) { T->SetFont(FSlateFontInfo(BaslikFontu.Get(), Boyut)); }
	return T;
}

UWidget* UEnvanterEkrani::SimgeKur(EEnvanterSimge Simge, float Boyut, const FLinearColor& Renk) const
{
	USizeBox* K = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	K->SetWidthOverride(Boyut);
	K->SetHeightOverride(Boyut);
	UOdaSimgesi* S = WidgetTree->ConstructWidget<UOdaSimgesi>(UOdaSimgesi::StaticClass());
	S->Simge = Simge;
	S->Renk = Renk;
	K->SetContent(S);
	return K;
}

UBorder* UEnvanterEkrani::SatirKur(EEnvanterSimge Simge, const FLinearColor& SimgeRenk, const FString& Ad, const FString& Alt, const FLinearColor& AltRenk, bool bSoluk, bool bSecili) const
{
	UBorder* Zemin = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Zemin->SetBrush(SatirFircasi(bSecili, false));
	Zemin->SetPadding(FMargin(12.f, 4.f));
	UHorizontalBox* H = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Zemin->SetContent(H);
	UHorizontalBoxSlot* S = H->AddChildToHorizontalBox(SimgeKur(Simge, 30.f, SimgeRenk));
	S->SetVerticalAlignment(VAlign_Center);
	S->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	UVerticalBox* V = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	V->AddChildToVerticalBox(Yazi(Ad, FNormal, bSoluk ? GSonuk : GKemik, true));
	V->AddChildToVerticalBox(Yazi(Alt, FKucuk, AltRenk));
	Doldur(H->AddChildToHorizontalBox(V))->SetVerticalAlignment(VAlign_Center);
	return Zemin;
}

UWidget* UEnvanterEkrani::TusKutusu(const FString& TusAdi, const FString& Ad, bool bVurgulu) const
{
	UHorizontalBox* H = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UBorder* K = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	K->SetBrush(KutuFirca(bVurgulu ? GAmber : GSeffaf, 3.f, bVurgulu ? GAmber : GSonuk, 1.f));
	K->SetPadding(FMargin(8.f, 2.f));
	K->SetContent(Yazi(TusAdi, FKucuk, bVurgulu ? GZemin : GKemik, true));
	H->AddChildToHorizontalBox(K)->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* S = H->AddChildToHorizontalBox(Yazi(Ad, bVurgulu ? FNormal : FKucuk, bVurgulu ? GKemik : GSonuk, bVurgulu));
	S->SetVerticalAlignment(VAlign_Center);
	S->SetPadding(FMargin(9.f, 0.f, 0.f, 0.f));
	return H;
}

// ===================== kurulum =====================

void UEnvanterEkrani::Kur()
{
	if (bKuruldu || !WidgetTree) { return; }
	UCanvasPanel* Kok = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Kok)
	{
		UE_LOG(LogEnvanter, Warning, TEXT("EnvanterEkrani: kok widget CanvasPanel degil, ekran kurulamadi."));
		return;
	}
	for (const TCHAR* Ad : { TEXT("EnvanterBaslik"), TEXT("OdaSutunu"), TEXT("KasaSutunu"), TEXT("MuhurSutunu") })
	{
		if (UWidget* Eski = WidgetTree->FindWidget(FName(Ad))) { Eski->SetVisibility(ESlateVisibility::Collapsed); }
	}
	BaslikFontu = LoadObject<UObject>(nullptr, TEXT("/Game/Mahzen/UI/F_Mahzen.F_Mahzen"), nullptr, LOAD_NoWarn);

	auto Yatay = [this]() { return WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()); };
	auto Dikey = [this]() { return WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()); };
	auto Kutu = [this](const FSlateBrush& Firca, const FMargin& Pay, UWidget* Ic)
	{
		UBorder* B = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(Firca);
		B->SetPadding(Pay);
		if (Ic) { B->SetContent(Ic); }
		return B;
	};
	auto Genis = [this](float En, UWidget* Ic)
	{
		USizeBox* K = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		K->SetWidthOverride(En);
		K->SetContent(Ic);
		return K;
	};
	auto Bosluk = [this](UHorizontalBox* H) { Doldur(H->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass()))); };

	// arkadaki oyun okumayı bozmasın: bütün ekran karartılır
	if (UCanvasPanelSlot* S = Kok->AddChildToCanvas(Kutu(KutuFirca(FLinearColor(0.f, 0.f, 0.f, 0.82f), 0.f), FMargin(0.f), nullptr)))
	{
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	UVerticalBox* Ana = Dikey();
	USizeBox* Dis = Genis(1840.f, Kutu(KutuFirca(GZemin, 8.f, GCerceve, 1.f), FMargin(30.f, 20.f, 30.f, 16.f), Ana));
	Dis->SetHeightOverride(1010.f);
	if (UCanvasPanelSlot* S = Kok->AddChildToCanvas(Dis))
	{
		S->SetAnchors(FAnchors(0.5f, 0.5f));
		S->SetAlignment(FVector2D(0.5, 0.5));
		S->SetAutoSize(true);
	}

	// --- üst şerit: sekmeler | ilerleme | çakmak, fener, can ---
	UHorizontalBox* Ust = Yatay();
	Ana->AddChildToVerticalBox(Ust);
	for (int32 i = 0; i < 2; ++i)
	{
		TxtSekme[i] = Baslik(FString(), 26);
		BrdSekme[i] = Kutu(KutuFirca(GSeffaf, 4.f), FMargin(20.f, 10.f, 20.f, 4.f), TxtSekme[i]);
		UHorizontalBoxSlot* S = Ust->AddChildToHorizontalBox(BrdSekme[i]);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		SabitAlanlar.Add({ BrdSekme[i].Get(), [this, i]() { SayfaSec(i == 0 ? SayfaOdalar : SayfaCanta); } });
	}
	Bosluk(Ust);
	{
		UVerticalBox* V = Dikey();
		TxtIlerleme = Yazi(FString(), FNormal, GKemik, true);
		V->AddChildToVerticalBox(TxtIlerleme)->SetHorizontalAlignment(HAlign_Center);
		BrdIlerleme = Kutu(KutuFirca(GKan, 3.f), FMargin(0.f), nullptr);
		USizeBox* Dolu = Genis(0.f, BrdIlerleme);
		Dolu->SetHeightOverride(6.f);
		UBorder* Yol = Kutu(KutuFirca(GCerceve, 3.f), FMargin(0.f), nullptr);
		Yol->SetHorizontalAlignment(HAlign_Left);   // içerikten önce: hizayı yuva eklenirken kopyalıyor
		Yol->SetContent(Dolu);
		V->AddChildToVerticalBox(Genis(300.f, Yol))->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		Ust->AddChildToHorizontalBox(V)->SetVerticalAlignment(VAlign_Center);
	}
	Bosluk(Ust);
	auto Gosterge = [&](EEnvanterSimge Simge, TObjectPtr<UTextBlock>& Txt)
	{
		UHorizontalBoxSlot* S = Ust->AddChildToHorizontalBox(SimgeKur(Simge, 28.f, GSonuk));
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(26.f, 0.f, 8.f, 0.f));
		Txt = Yazi(FString(), FNormal, GKemik, true);
		Ust->AddChildToHorizontalBox(Txt)->SetVerticalAlignment(VAlign_Center);
	};
	Gosterge(EEnvanterSimge::Cakmak, TxtGaz);
	Gosterge(EEnvanterSimge::Pil, TxtPil);
	Gosterge(EEnvanterSimge::Kalp, TxtCan);

	// --- sıradaki adım ---
	{
		UHorizontalBox* H = Yatay();
		UHorizontalBoxSlot* S = H->AddChildToHorizontalBox(Yazi(TEXT("SIRADAKİ ADIM"), FKucuk, GAmber, true));
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));
		TxtAdim = Yazi(FString(), FNormal, GKemik);
		H->AddChildToHorizontalBox(TxtAdim)->SetVerticalAlignment(VAlign_Center);
		UBorder* B = Kutu(KutuFirca(GAmberZemin, 4.f), FMargin(18.f, 9.f), H);
		Ana->AddChildToVerticalBox(B)->SetPadding(FMargin(0.f, 14.f, 0.f, 14.f));
		SabitAlanlar.Add({ B, [this]() { if (!AdimOdasi.IsEmpty()) { Sayfa = SayfaOdalar; OdaSec(AdimOdasi); } } });
	}

	// --- gövde: liste | plan | ayrıntı ---
	UHorizontalBox* Govde = Yatay();
	Doldur(Ana->AddChildToVerticalBox(Govde));
	const FSlateBrush PanelFirca = KutuFirca(GPanel, 6.f, GCerceve, 1.f);

	UVerticalBox* Sol = Dikey();
	TxtListeBaslik = Yazi(FString(), FKucuk, GSonuk, true);
	Sol->AddChildToVerticalBox(TxtListeBaslik)->SetPadding(FMargin(12.f, 0.f, 0.f, 8.f));
	KaydirmaKutusu = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	{
		FScrollBarStyle Cubuk = KaydirmaKutusu->GetWidgetBarStyle();
		const FSlateBrush Tutamak = KutuFirca(GSonuk * 0.6f, 2.f);
		Cubuk.SetNormalThumbImage(Tutamak).SetHoveredThumbImage(Tutamak).SetDraggedThumbImage(Tutamak);
		KaydirmaKutusu->SetWidgetBarStyle(Cubuk);
		KaydirmaKutusu->SetScrollbarThickness(FVector2D(4.0, 4.0));
	}
	KaydirmaKutusu->SetIsFocusable(false);   // tıklama klavye odağını oyundan almasın
	PnlSatirlar = Dikey();
	KaydirmaKutusu->AddChild(PnlSatirlar);
	Doldur(Sol->AddChildToVerticalBox(KaydirmaKutusu));
	Govde->AddChildToHorizontalBox(Genis(400.f, Kutu(PanelFirca, FMargin(12.f, 14.f), Sol)));

	UVerticalBox* Orta = Dikey();
	{
		UHorizontalBox* H = Yatay();
		for (int32 i = 0; i < 2; ++i)
		{
			TxtKat[i] = Yazi(FString(), FNormal, GKemik, true);
			BrdKat[i] = Kutu(KutuFirca(GSeffaf, 4.f), FMargin(16.f, 6.f), TxtKat[i]);
			H->AddChildToHorizontalBox(BrdKat[i])->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
			SabitAlanlar.Add({ BrdKat[i].Get(), [this, i]() { KatSec(i + 1); } });
		}
		Orta->AddChildToVerticalBox(H)->SetPadding(FMargin(4.f, 0.f, 0.f, 6.f));
	}
	KatPlani = WidgetTree->ConstructWidget<UKatPlaniWidget>(UKatPlaniWidget::StaticClass());
	Doldur(Orta->AddChildToVerticalBox(KatPlani));
	{
		// lejant: odaların boyandığı simge ve renklerin aynısı
		UHorizontalBox* H = Yatay();
		const TPair<EPlanDurum, const TCHAR*> Satirlar[] = { { EPlanDurum::Kilitli, TEXT("Kilitli") }, { EPlanDurum::Acik, TEXT("Açık") },
			{ EPlanDurum::Yapilacak, TEXT("Şimdi yapabilirsin") }, { EPlanDurum::Lanetli, TEXT("Lanetli (bitti)") } };
		for (const auto& L : Satirlar)
		{
			if (L.Key != EPlanDurum::Kilitli && L.Key != EPlanDurum::Acik && AKarakolDava::Bul(GetWorld())) { continue; }   // Karakolda lanet yok
			UHorizontalBoxSlot* S = H->AddChildToHorizontalBox(SimgeKur(PlanSimgesi(L.Key), 24.f, PlanRengi(L.Key)));
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(14.f, 0.f, 7.f, 0.f));
			H->AddChildToHorizontalBox(Yazi(L.Value, FKucuk, GSonuk))->SetVerticalAlignment(VAlign_Center);
		}
		UVerticalBoxSlot* S = Orta->AddChildToVerticalBox(H);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	}
	Doldur(Govde->AddChildToHorizontalBox(Kutu(PanelFirca, FMargin(12.f, 12.f), Orta)))->SetPadding(FMargin(16.f, 0.f));

	PnlDetay = Dikey();
	Govde->AddChildToHorizontalBox(Genis(420.f, Kutu(PanelFirca, FMargin(22.f, 20.f), PnlDetay)));

	// --- alt şerit: tuşlar (ayarlardaki güncel atamalar) ---
	UHorizontalBox* Alt = Yatay();
	Ana->AddChildToVerticalBox(Alt)->SetPadding(FMargin(2.f, 14.f, 0.f, 0.f));
	const TPair<FString, const TCHAR*> Tuslar[] = { { TEXT("↑ ↓"), TEXT("Seç") }, { TEXT("← →"), TEXT("Odalar / Çanta") }, { TEXT("1  2"), TEXT("Kat") },
		{ TEXT("Fare"), TEXT("Tıklayarak seç") }, { Tus(TEXT("Envanter")), TEXT("Kapat") } };
	for (const auto& T : Tuslar)
	{
		Alt->AddChildToHorizontalBox(TusKutusu(T.Key, T.Value, false))->SetPadding(FMargin(0.f, 0.f, 34.f, 0.f));
	}
	bKuruldu = true;
}

// ===================== yenileme =====================

void UEnvanterEkrani::Yenile(bool bZorla)
{
	if (!bKuruldu) { return; }

	const double Simdi = FPlatformTime::Seconds();
	TArray<FString> Canta = UEtkilesimSunucu::CantaOku(GetOwningPlayerPawn());
	if (BirakmaOncesiSayi >= 0)
	{
		if (Canta.Num() < BirakmaOncesiSayi || Simdi - BirakmaZamani > 0.8) { BirakmaOncesiSayi = -1; }
		else { Canta.RemoveSingle(BirakilanAd); }
	}

	OdalariOku(Canta);
	EsyalariOku(Canta);
	SiradakiAdim();
	if (!OdaBul(SeciliOda))
	{
		const FOda* Ilk = Odalar.FindByPredicate([this](const FOda& O) { return O.Kat == Kat; });
		SeciliOda = Ilk ? Ilk->Plan.Kimlik : FString();
	}
	Ipucu.Reset();
	if (const AGorevYoneticisi* G = AGorevYoneticisi::Bul(this))
	{
		const TArray<FString>& N = G->NotlariOku();
		for (int32 i = FMath::Max(0, N.Num() - 3); i < N.Num(); ++i) { Ipucu += (Ipucu.IsEmpty() ? TEXT("") : TEXT("\n")) + N[i]; }
	}
	UstSeritYenile();

	// satırlar ve ayrıntı yalnız içerik değişince yeniden kurulur
	FString Imza = FString::Printf(TEXT("%d|%d|%s|%d|%d|%d|%s"), Sayfa, Kat, *SeciliOda, SeciliEsya, Gaz, GizliAnahtar, *Ipucu);
	for (const FOda& O : Odalar) { Imza += FString::Printf(TEXT("|%d%d%d"), O.AnahtarDurum, O.LanetDurum, O.bAskida ? 1 : 0) + O.AnahtarKimde + O.LanetKimde; }
	for (const FEsya& E : Esyalar) { Imza += TEXT("|") + E.Ad + FString::FromInt(E.Adet); }
	if (!bZorla && Imza == SonImza) { return; }
	SonImza = Imza;

	TArray<FPlanOda> Plan;
	for (const FOda& O : Odalar) { Plan.Add(O.Plan); }
	const FString Vurgu = Sayfa == SayfaOdalar ? SeciliOda : Esyalar.IsValidIndex(SeciliEsya) ? Esyalar[SeciliEsya].OdaKimligi : FString();
	KatPlani->Ayarla(Kat, Vurgu, Plan);

	Alanlar.Reset();
	UzerindeSatir.Reset();
	ListeKur();
	DetayKur();
}

void UEnvanterEkrani::UstSeritYenile()
{
	int32 Lanetli = 0, KatBiten[2] = { 0, 0 }, KatToplam[2] = { 0, 0 };
	for (const FOda& O : Odalar)
	{
		++KatToplam[O.Kat - 1];
		if (O.LanetDurum == 2) { ++Lanetli; ++KatBiten[O.Kat - 1]; }
	}
	int32 Adet = GizliAnahtar;
	for (const FEsya& E : Esyalar) { Adet += E.Adet; }

	for (int32 i = 0; i < 2; ++i)
	{
		const bool bAktif = (i == 0) == (Sayfa == SayfaOdalar);
		TxtSekme[i]->SetText(FText::FromString(i == 0 ? FString(TEXT("ODALAR")) : FString::Printf(TEXT("ÇANTA  %d"), Adet)));
		TxtSekme[i]->SetColorAndOpacity(FSlateColor(bAktif ? GKemik : GSonuk));
		BrdSekme[i]->SetBrush(bAktif ? KutuFirca(GAmberZemin, 4.f, GAmber, 1.5f) : KutuFirca(GSeffaf, 4.f, GCerceve, 1.f));
		const bool bKat = Kat == i + 1;
		const TCHAR* Bur = OyuncuKati == i + 1 ? TEXT("   buradasın") : TEXT("");
		TxtKat[i]->SetText(FText::FromString(KatToplam[i] > 0 ? FString::Printf(TEXT("%d. KAT   %d / %d%s"), i + 1, KatBiten[i], KatToplam[i], Bur) : FString::Printf(TEXT("%d. KAT%s"), i + 1, Bur)));
		TxtKat[i]->SetColorAndOpacity(FSlateColor(bKat ? GKemik : GSonuk));
		BrdKat[i]->SetBrush(bKat ? KutuFirca(GAmberZemin, 4.f, GAmber, 1.5f) : KutuFirca(GSeffaf, 4.f, GCerceve, 1.f));
	}

	const AKarakolDava* Dv = AKarakolDava::Bul(GetWorld());
	TxtIlerleme->SetText(FText::FromString(Dv ? FString::Printf(TEXT("Not %d / 5    Eşya %d / 4    Kâğıt %d / 4"), Dv->Sayi(EKarTur::Not), Dv->Sayi(EKarTur::Esya), Dv->Sayi(EKarTur::Kagit)) : FString::Printf(TEXT("Lanetlenen oda  %d / %d"), Lanetli, Odalar.Num())));
	if (USizeBox* Dolu = Cast<USizeBox>(BrdIlerleme->GetParent())) { Dolu->SetWidthOverride(Odalar.Num() > 0 ? 300.f * Lanetli / Odalar.Num() : 0.f); }

	auto Deger = [](UTextBlock* T, const FString& M, bool bUyari)
	{
		T->SetText(FText::FromString(M));
		T->SetColorAndOpacity(FSlateColor(bUyari ? PlanRengi(EPlanDurum::Lanetli) : GKemik));
	};
	if (Dv) { Deger(TxtGaz, FString::Printf(TEXT("Kaset %d / 4"), Dv->Sayi(EKarTur::Kaset)), false); }
	else Deger(TxtGaz, bCakmakVar ? FString::Printf(TEXT("Çakmak: %d yakış"), Gaz) : FString(TEXT("Çakmak yok")), Gaz == 0);
	const APawn* Pawn = GetOwningPlayerPawn();
	const UFenerPili* Pil = Pawn ? Pawn->FindComponentByClass<UFenerPili>() : nullptr;
	const float PilOran = Pil ? Pil->KalanYuzde() : 0.f;
	Deger(TxtPil, FString::Printf(TEXT("Fener %%%d"), FMath::RoundToInt(PilOran * 100.f)), PilOran < 0.2f);
	const UCanBileseni* Can = Pawn ? Pawn->FindComponentByClass<UCanBileseni>() : nullptr;
	const float CanDeger = Can ? Can->Can : UCanBileseni::MaksCan;
	Deger(TxtCan, FString::Printf(TEXT("Can %%%d"), FMath::RoundToInt(CanDeger / UCanBileseni::MaksCan * 100.f)), CanDeger < 35.f);
	TxtAdim->SetText(FText::FromString(Adim));
}

void UEnvanterEkrani::ListeKur()
{
	PnlSatirlar->ClearChildren();
	UWidget* SeciliSatir = nullptr;
	auto Ekle = [&](UBorder* Satir, bool bSecili, TFunction<void()> Is)
	{
		PnlSatirlar->AddChildToVerticalBox(Satir)->SetPadding(FMargin(0.f, 0.f, 0.f, 3.f));
		Alanlar.Add({ Satir, MoveTemp(Is) });
		if (bSecili) { SeciliSatir = Satir; }
	};

	if (Sayfa == SayfaOdalar)
	{
		TxtListeBaslik->SetText(FText::FromString(FString::Printf(TEXT("%d. KATTAKİ ODALAR"), Kat)));
		for (const FOda& O : Odalar)
		{
			if (O.Kat != Kat) { continue; }
			const bool bSec = O.Plan.Kimlik == SeciliOda;
			const FLinearColor R = PlanRengi(O.Plan.Durum);
			Ekle(SatirKur(PlanSimgesi(O.Plan.Durum), R, O.Plan.Ad, O.Durum, R, O.Plan.Durum == EPlanDurum::Kilitli, bSec), bSec, [this, K = O.Plan.Kimlik]() { OdaSec(K); });
		}
	}
	else
	{
		TxtListeBaslik->SetText(FText::FromString(TEXT("ÇANTANDAKİLER")));
		const TCHAR* GrupAdi[] = { TEXT("EŞYALAR"), TEXT("LANETLER"), TEXT("ANAHTARLAR") };
		const TCHAR* GrupBos[] = { TEXT("Çakmak, gaz, pil ve panzehir burada durur."), TEXT("Henüz lanet bulmadın."), TEXT("Kullanılacak anahtarın yok.") };
		for (int32 G = 0; G < 3; ++G)
		{
			PnlSatirlar->AddChildToVerticalBox(Yazi(GrupAdi[G], FKucuk, GAmber, true))->SetPadding(FMargin(12.f, G == 0 ? 2.f : 16.f, 0.f, 6.f));
			bool bVar = false;
			for (int32 i = 0; i < Esyalar.Num(); ++i)
			{
				const FEsya& E = Esyalar[i];
				if (E.Grup != G) { continue; }
				bVar = true;
				const EEnvanterSimge Simge = G == GrupLanet ? EEnvanterSimge::Alev : G == GrupAnahtar ? EEnvanterSimge::Anahtar : SarfSimgesi(E.Sarf);
				const FString Ad = E.Adet > 1 ? FString::Printf(TEXT("%s  ×%d"), *E.Gosterim, E.Adet) : E.Gosterim;
				Ekle(SatirKur(Simge, i == SeciliEsya ? GAmber : GKemik, Ad, E.Alt, GSonuk, false, i == SeciliEsya), i == SeciliEsya, [this, i]() { EsyaSec(i); });
			}
			if (!bVar) { PnlSatirlar->AddChildToVerticalBox(Yazi(GrupBos[G], FKucuk, GSonuk, false, true))->SetPadding(FMargin(12.f, 2.f)); }
			if (G == GrupAnahtar && GizliAnahtar > 0)
			{
				PnlSatirlar->AddChildToVerticalBox(Yazi(FString::Printf(TEXT("+ %d anahtar: kapısı zaten açık"), GizliAnahtar), FKucuk, GSonuk))->SetPadding(FMargin(12.f, 6.f));
			}
		}
	}
	if (bGorunumeKaydir && SeciliSatir) { KaydirmaKutusu->ScrollWidgetIntoView(SeciliSatir, false, EDescendantScrollDestination::IntoView, 40.f); }
	bGorunumeKaydir = false;
}

void UEnvanterEkrani::DetayKur()
{
	PnlDetay->ClearChildren();
	if (Sayfa == SayfaOdalar)
	{
		if (const FOda* O = OdaBul(SeciliOda)) { OdaDetayi(*O); }
	}
	else if (Esyalar.IsValidIndex(SeciliEsya)) { EsyaDetayi(Esyalar[SeciliEsya]); }
	else
	{
		PnlDetay->AddChildToVerticalBox(Baslik(TEXT("Çantan boş"), FBuyuk));
		PnlDetay->AddChildToVerticalBox(Yazi(TEXT("Evde bulduğun anahtarlar, lanetler ve eşyalar burada görünür."), FNormal, GSonuk, false, true))->SetPadding(FMargin(0.f, 10.f));
	}
	if (!Ipucu.IsEmpty())
	{
		Doldur(PnlDetay->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())));
		PnlDetay->AddChildToVerticalBox(Yazi(TEXT("BULDUĞUN NOTLAR"), FKucuk, GAmber, true))->SetPadding(FMargin(0.f, 12.f, 0.f, 6.f));
		PnlDetay->AddChildToVerticalBox(Yazi(Ipucu, FKucuk, GKemik, false, true));
	}
}

void UEnvanterEkrani::OdaDetayi(const FOda& O)
{
	const FLinearColor R = PlanRengi(O.Plan.Durum);
	PnlDetay->AddChildToVerticalBox(Baslik(O.Plan.Ad, FBuyuk));
	PnlDetay->AddChildToVerticalBox(Yazi(FString::Printf(TEXT("%d. kat"), O.Kat), FNormal, GSonuk))->SetPadding(FMargin(0.f, 2.f, 0.f, 16.f));

	// üç aşama: anahtar -> kapı -> lanet
	const bool bLanetli = O.LanetDurum == 2, bAcik = O.AnahtarDurum == 2;
	auto Asama = [&](const TCHAR* Ad, const FString& Durum, int32 D)   // D: 0 yok, 1 hazır, 2 bitti
	{
		UHorizontalBox* H = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		const FLinearColor Dr = D == 2 ? PlanRengi(EPlanDurum::Acik) : D == 1 ? GAmber : GSonuk;
		UHorizontalBoxSlot* S = H->AddChildToHorizontalBox(SimgeKur(D == 2 ? EEnvanterSimge::Tik : D == 1 ? EEnvanterSimge::Unlem : EEnvanterSimge::Bos, 26.f, Dr));
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		USizeBox* K = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		K->SetWidthOverride(104.f);
		K->SetContent(Yazi(Ad, FNormal, GKemik, true));
		H->AddChildToHorizontalBox(K)->SetVerticalAlignment(VAlign_Center);
		Doldur(H->AddChildToHorizontalBox(Yazi(Durum, FNormal, Dr, false, true)))->SetVerticalAlignment(VAlign_Center);
		PnlDetay->AddChildToVerticalBox(H)->SetPadding(FMargin(0.f, 5.f));
	};
	const bool bAnahtarElde = GetOwningPlayerPawn() && UEtkilesimSunucu::CantaOku(GetOwningPlayerPawn()).Contains(O.AnahtarAdi);
	Asama(TEXT("Anahtar"), bAnahtarElde ? FString(TEXT("sende")) : !O.AnahtarKimde.IsEmpty() ? O.AnahtarKimde + TEXT(" taşıyor") : bAcik ? FString(TEXT("kullanıldı")) : FString(TEXT("bulunmadı")),
		bAcik ? 2 : bAnahtarElde ? 1 : 0);
	Asama(TEXT("Kapı"), bLanetli ? FString(TEXT("lanetle kapalı")) : bAcik ? FString(TEXT("kilidi açık")) : FString(TEXT("kilitli")), bAcik || bLanetli ? 2 : 0);
	Asama(TEXT("Lanet"), bLanetli ? FString(TEXT("yanıyor")) : O.bAskida ? FString(TEXT("askıda")) : O.LanetDurum == 1 ? FString(TEXT("sende"))
		: !O.LanetKimde.IsEmpty() ? O.LanetKimde + TEXT(" taşıyor") : FString(TEXT("bulunmadı")), bLanetli ? 2 : O.bAskida || O.LanetDurum == 1 ? 1 : 0);

	const FString E = Tus(TEXT("Muhurle")), F = Tus(TEXT("NotKapi"));
	const bool bYakilacak = !bLanetli && (O.bAskida || O.LanetDurum == 1);
	FString Is;
	if (bLanetli) { Is = TEXT("Burada işin bitti. Kapıya uzun süre yaklaşma: koridora taşan lanet canını azaltır."); }
	else if (O.bAskida) { Is = FString::Printf(TEXT("Kapının dışından askıdaki lanete bak ve [%s] ile yak."), *E); }
	else if (O.AnahtarDurum == 1) { Is = FString::Printf(TEXT("Kapıya bak ve [%s] ile aç. İçeride başka odaların anahtarı ya da laneti olabilir."), *F); }
	else if (O.LanetDurum == 1) { Is = FString::Printf(TEXT("Kapının dışındaki askılığa bak: [%s] ile as, tekrar [%s] ile yak."), *E, *E); }
	else if (!O.LanetKimde.IsEmpty()) { Is = TEXT("Laneti arkadaşın taşıyor. Askılığa o asabilir ya da sana bırakabilir."); }
	else if (bAcik) { Is = TEXT("Laneti başka bir odada ya da koridorda. Açık odaları ara."); }
	else if (!O.AnahtarKimde.IsEmpty()) { Is = TEXT("Anahtarı arkadaşın taşıyor. Kapıyı o açabilir; açılan kapıyı herkes kullanır."); }
	else { Is = TEXT("Önce anahtarını bul: koridorları ve açık odaları ara."); }

	PnlDetay->AddChildToVerticalBox(Yazi(TEXT("NE YAPMALI"), FKucuk, R, true))->SetPadding(FMargin(0.f, 22.f, 0.f, 6.f));
	PnlDetay->AddChildToVerticalBox(Yazi(Is, FNormal, GKemik, false, true));
	if (bYakilacak)
	{
		PnlDetay->AddChildToVerticalBox(Yazi(TEXT("YAKMADAN ÖNCE"), FKucuk, PlanRengi(EPlanDurum::Lanetli), true))->SetPadding(FMargin(0.f, 20.f, 0.f, 6.f));
		PnlDetay->AddChildToVerticalBox(Yazi(FString(bAcik ? TEXT("") : TEXT("Bu odayı henüz aramadın. ")) + TEXT("Yanınca kapı kapanır; içeride kalan anahtar ve lanetleri önce al. Odada kimse olmamalı."), FNormal, GKemik, false, true));
		if (Gaz == 0) { PnlDetay->AddChildToVerticalBox(Yazi(TEXT("Yakmak için gazlı çakmak gerekir, sende yok."), FNormal, PlanRengi(EPlanDurum::Lanetli), true, true))->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f)); }
	}
}

void UEnvanterEkrani::EsyaDetayi(const FEsya& E)
{
	const EEnvanterSimge Simge = E.Grup == GrupLanet ? EEnvanterSimge::Alev : E.Grup == GrupAnahtar ? EEnvanterSimge::Anahtar : SarfSimgesi(E.Sarf);
	PnlDetay->AddChildToVerticalBox(SimgeKur(Simge, 84.f, GAmber))->SetHorizontalAlignment(HAlign_Left);
	UTextBlock* Ad = Baslik(E.Gosterim, FBuyuk);
	Ad->SetAutoWrapText(true);
	PnlDetay->AddChildToVerticalBox(Ad)->SetPadding(FMargin(0.f, 12.f, 0.f, 2.f));
	PnlDetay->AddChildToVerticalBox(Yazi(E.Adet > 1 ? FString::Printf(TEXT("%d tane"), E.Adet) : E.Alt, FNormal, GSonuk))->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));

	FString Ne, Nasil;
	if (E.Sarf == 1)
	{
		Ne = TEXT("Askıya astığın laneti yakar. Her yakış 1 gaz harcar.");
		Nasil = CakmakGazi(E.Ad) > 0 ? TEXT("Kendiliğinden kullanılır: askıdaki lanete bakıp yakman yeter.") : TEXT("Gazı bitti. Çakmak Gazı ile doldur.");
	}
	else if (E.Sarf == 2) { Ne = TEXT("En boş çakmağını tamamen doldurur (4 yakış)."); Nasil = bCakmakVar ? TEXT("Çakmağın doluysa harcanmaz.") : TEXT("Çantanda çakmak yok, önce çakmak bul."); }
	else if (E.Sarf == 3) { Ne = TEXT("Fenerinin pilini tamamen doldurur."); Nasil = TEXT("Fener titremeye başlayınca tak; erken takarsan kalan pil boşa gider."); }
	else if (E.Sarf == 4) { Ne = TEXT("Canını 60 yeniler ve 12 saniye lanetten korur."); Nasil = TEXT("Canın doluysa harcanmaz."); }
	else if (E.Grup == GrupLanet) { Ne = TEXT("Planda işaretli odayı lanetler."); Nasil = TEXT("Kapının dışındaki askılığa as, sonra çakmakla yak."); }
	else
	{
		Ne = E.OdaKimligi.IsEmpty() ? TEXT("Bir koridor kapısını açar.") : TEXT("Planda işaretli odanın kapılarını açar.");
		Nasil = FString::Printf(TEXT("Kapıya bak ve [%s] tuşuna bas."), *Tus(TEXT("NotKapi")));
	}
	PnlDetay->AddChildToVerticalBox(Yazi(TEXT("NE İŞE YARAR"), FKucuk, GAmber, true))->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
	PnlDetay->AddChildToVerticalBox(Yazi(Ne, FNormal, GKemik, false, true));
	PnlDetay->AddChildToVerticalBox(Yazi(TEXT("NASIL KULLANILIR"), FKucuk, GAmber, true))->SetPadding(FMargin(0.f, 18.f, 0.f, 6.f));
	PnlDetay->AddChildToVerticalBox(Yazi(Nasil, FNormal, GKemik, false, true))->SetPadding(FMargin(0.f, 0.f, 0.f, 22.f));

	auto Dugme = [&](const TCHAR* Eylem, const TCHAR* Metin, bool bVurgulu, TFunction<void()> Is)
	{
		UBorder* B = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(KutuFirca(bVurgulu ? GAmberZemin : GSeffaf, 4.f, bVurgulu ? GAmber : GCerceve, 1.5f));
		B->SetPadding(FMargin(14.f, 10.f));
		B->SetContent(TusKutusu(Tus(Eylem), Metin, bVurgulu));
		PnlDetay->AddChildToVerticalBox(B)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		Alanlar.Add({ B, MoveTemp(Is) });
	};
	if (E.Sarf >= 2) { Dugme(TEXT("Muhurle"), TEXT("Kullan"), true, [this]() { SeciliyiKullan(); }); }
	Dugme(TEXT("AnahtarBirak"), TEXT("Yere bırak"), false, [this]() { SeciliyiBirak(GetOwningPlayerPawn()); });
}

// ===================== girdi =====================

bool UEnvanterEkrani::TusGirdi(EEnvanterTusu T)
{
	if (UEnvanterEkrani* E = Aktif())
	{
		E->TusIsle(T);
		return true;
	}
	return false;
}

void UEnvanterEkrani::TusIsle(EEnvanterTusu T)
{
	switch (T)
	{
	case EEnvanterTusu::Sol:
	case EEnvanterTusu::Sag:
		SayfaSec(Sayfa == SayfaOdalar ? SayfaCanta : SayfaOdalar);
		break;
	case EEnvanterTusu::Yukari:
	case EEnvanterTusu::Asagi:
	{
		const int32 Yon = T == EEnvanterTusu::Asagi ? 1 : -1;
		bGorunumeKaydir = true;
		if (Sayfa == SayfaCanta)
		{
			if (Esyalar.Num() > 0) { EsyaSec((SeciliEsya + Yon + Esyalar.Num()) % Esyalar.Num()); }
			break;
		}
		TArray<FString> KatOdalari;
		for (const FOda& O : Odalar) { if (O.Kat == Kat) { KatOdalari.Add(O.Plan.Kimlik); } }
		if (KatOdalari.Num() > 0) { OdaSec(KatOdalari[(KatOdalari.IndexOfByKey(SeciliOda) + Yon + KatOdalari.Num()) % KatOdalari.Num()]); }
		break;
	}
	case EEnvanterTusu::Sayi1: KatSec(1); break;
	case EEnvanterTusu::Sayi2: KatSec(2); break;
	case EEnvanterTusu::KatDegis: KatSec(3 - Kat); break;
	case EEnvanterTusu::Kullan: SeciliyiKullan(); break;
	}
}

void UEnvanterEkrani::OdaSec(const FString& Kimlik)
{
	if (const FOda* O = OdaBul(Kimlik))
	{
		Kat = O->Kat;
		SeciliOda = Kimlik;
		Yenile(true);
	}
}

void UEnvanterEkrani::EsyaSec(int32 No)
{
	SeciliEsya = No;
	if (Esyalar.IsValidIndex(No) && Esyalar[No].Kat > 0) { Kat = Esyalar[No].Kat; }   // plan eşyanın odasını göstersin
	Yenile(true);
}

void UEnvanterEkrani::SayfaSec(int32 Yeni)
{
	Sayfa = Yeni;
	KaydirmaKutusu->ScrollToStart();
	if (Sayfa == SayfaCanta) { EsyaSec(SeciliEsya); }
	else { OdaSec(SeciliOda); }
}

void UEnvanterEkrani::KatSec(int32 Yeni)
{
	Kat = Yeni;
	const FOda* O = OdaBul(SeciliOda);
	if (Sayfa == SayfaOdalar && O && O->Kat != Kat)
	{
		const FOda* Is = OdaBul(AdimOdasi);
		const FOda* Ilk = Is && Is->Kat == Kat ? Is : Odalar.FindByPredicate([this](const FOda& X) { return X.Kat == Kat; });
		SeciliOda = Ilk ? Ilk->Plan.Kimlik : FString();
	}
	Yenile(true);
}

FReply UEnvanterEkrani::NativeOnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Olay)
{
	if (Olay.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Handled(); }
	const FVector2D Nokta = Olay.GetScreenSpacePosition();
	const FString Oda = KatPlani ? KatPlani->OdaBul(Nokta) : FString();
	if (!Oda.IsEmpty())
	{
		Sayfa = SayfaOdalar;
		bGorunumeKaydir = true;
		OdaSec(Oda);
		return FReply::Handled();
	}
	for (const TArray<FTiklanan>* Dizi : { &SabitAlanlar, &Alanlar })
	{
		for (const FTiklanan& A : *Dizi)
		{
			if (A.Alan.IsValid() && A.Alan->GetCachedGeometry().IsUnderLocation(Nokta))
			{
				if (Dizi == &Alanlar && PnlSatirlar->HasChild(A.Alan.Get()) && !KaydirmaKutusu->GetCachedGeometry().IsUnderLocation(Nokta)) { continue; }   // kaydırılıp gizlenen satır
				const TFunction<void()> Is = A.Is;   // iş listeyi yeniden kurar, dizi değişir
				Is();
				return FReply::Handled();
			}
		}
	}
	return FReply::Handled();   // tıklama arkadaki oyuna geçmesin
}

FReply UEnvanterEkrani::NativeOnMouseButtonDoubleClick(const FGeometry& Geo, const FPointerEvent& Olay)
{
	return NativeOnMouseButtonDown(Geo, Olay);   // hızlı ikinci tıklama da tıklamadır
}

FReply UEnvanterEkrani::NativeOnMouseMove(const FGeometry& Geo, const FPointerEvent& Olay)
{
	const FVector2D Nokta = Olay.GetScreenSpacePosition();
	if (KatPlani) { KatPlani->UzerindeAyarla(KatPlani->OdaBul(Nokta)); }

	UBorder* Yeni = nullptr;
	int32 No = 0;
	const int32 SeciliNo = Sayfa == SayfaCanta ? SeciliEsya : INDEX_NONE;
	for (const FTiklanan& A : Alanlar)
	{
		UBorder* B = Cast<UBorder>(A.Alan.Get());
		if (B && PnlSatirlar->HasChild(B))
		{
			if (B->GetCachedGeometry().IsUnderLocation(Nokta)) { Yeni = B; break; }
			++No;
		}
	}
	if (Yeni && Sayfa == SayfaOdalar)
	{
		TArray<const FOda*> KatOdalari;
		for (const FOda& O : Odalar) { if (O.Kat == Kat) { KatOdalari.Add(&O); } }
		if (KatOdalari.IsValidIndex(No))
		{
			if (KatPlani) { KatPlani->UzerindeAyarla(KatOdalari[No]->Plan.Kimlik); }   // listede gezinince planda da parlar
			if (KatOdalari[No]->Plan.Kimlik == SeciliOda) { Yeni = nullptr; }
		}
	}
	else if (No == SeciliNo) { Yeni = nullptr; }
	if (UzerindeSatir.Get() != Yeni)
	{
		if (UBorder* Eski = UzerindeSatir.Get()) { Eski->SetBrush(SatirFircasi(false, false)); }
		if (Yeni) { Yeni->SetBrush(SatirFircasi(false, true)); }
		UzerindeSatir = Yeni;
	}
	return FReply::Handled();
}

// ===================== kullan / bırak =====================

void UEnvanterEkrani::SeciliyiKullan()
{
	if (Sayfa != SayfaCanta || !Esyalar.IsValidIndex(SeciliEsya) || Esyalar[SeciliEsya].Sarf < 2) { return; }   // anahtar, lanet, çakmak buradan kullanılmaz
	APawn* Pawn = GetOwningPlayerPawn();
	UEtkilesimSunucu* Es = Pawn ? Pawn->FindComponentByClass<UEtkilesimSunucu>() : nullptr;
	if (!Es) { return; }
	const FString Ad = Esyalar[SeciliEsya].Ad;
	UE_LOG(LogEnvanter, Log, TEXT("EnvanterEkrani: %s kullaniliyor"), *Ad);
	Es->EsyaKullan(Ad);
	Kapat();   // sonuç (hareket + mesaj) oyunda görünür
}

bool UEnvanterEkrani::SecileniBirak(APawn* Pawn)
{
	if (UEnvanterEkrani* E = Aktif())
	{
		E->SeciliyiBirak(Pawn);
		return true;
	}
	return false;
}

void UEnvanterEkrani::SeciliyiBirak(APawn* Pawn)
{
	if (!Pawn || Sayfa != SayfaCanta || !Esyalar.IsValidIndex(SeciliEsya)) { return; }
	UEtkilesimSunucu* Es = Pawn->FindComponentByClass<UEtkilesimSunucu>();
	if (!Es)
	{
		UE_LOG(LogEnvanter, Warning, TEXT("EnvanterEkrani: pawn'da EtkilesimSunucu yok, esya birakilamadi."));
		return;
	}

	const FString Ad = Esyalar[SeciliEsya].Ad;
	BirakmaOncesiSayi = UEtkilesimSunucu::CantaOku(Pawn).Num();
	BirakilanAd = Ad;
	BirakmaZamani = FPlatformTime::Seconds();
	UE_LOG(LogEnvanter, Log, TEXT("EnvanterEkrani: esya firlatiliyor: %s"), *Ad);
	// Sol el önüne/aşağıya uzanıp bırakır.
	if (const UCameraComponent* Kam = Pawn->FindComponentByClass<UCameraComponent>())
	{
		const FVector Nokta = Kam->GetComponentLocation() + Kam->GetForwardVector() * 38.f - Kam->GetRightVector() * 5.f - FVector(0.f, 0.f, 22.f);
		UElBileseni::ElUzat(Pawn, FBox(Nokta - FVector(5.f), Nokta + FVector(5.f)), EElPozu::Al, 0.45f);
	}
	Es->EsyaBirak(Ad);
	Yenile(true);
}
