#include "EtkilesimIpucuHUD.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "AnahtarDagitici.h"
#include "EngineUtils.h"
#include "MobilyaYoneticisi.h"
#include "EnvanterEkrani.h"
#include "HaritaEkrani.h"
#include "MahzenArayuz.h"

bool EtkilesimIpucuYardim::MenuAcik(const UWorld* W)
{
	if (UEnvanterEkrani::Aktif() || UMahzenArayuz::DuraklatmaAcikMi()) { return true; }
	const UHaritaEkraniAltSistemi* H = W ? W->GetSubsystem<UHaritaEkraniAltSistemi>() : nullptr;
	return H && H->Acik();
}

void SEtkilesimIpucu::Construct(const FArguments& Args)
{
	SetVisibility(EVisibility::HitTestInvisible);
}

namespace
{
	uint64 GIpucuKare = 0;
	float GIpucuEn = 1.0e9f;
	const void* GIpucuSahip = nullptr;
}

void SEtkilesimIpucu::Ayarla(bool bYeniHedef, bool bYeniKutuVar, const FBox2D& PikselKutu, const FVector2D& ViewportPiksel, const FString& YeniIsim, const FString& YeniEylem, const FString& YeniTus, float DeltaSn, float Mesafe)
{
	// 23.12: eski BP "E Mühürle/Lanetle" ipucu gösterilmez (duvara bakarken de çıkıyor, askılık yazısıyla çift oluyordu).
	if (YeniTus == TEXT("E") && (YeniEylem.Contains(TEXT("Mühürle")) || YeniEylem.Contains(TEXT("Lanetle"))))
	{
		bYeniHedef = false;
		bYeniKutuVar = false;
	}
	// Aynı karede birden çok ipucu (mobilya + görev) hedef gösteriyorsa yalnız en yakın olanı çizilir.
	if (bYeniHedef)
	{
		if (GIpucuKare != GFrameCounter) { GIpucuKare = GFrameCounter; GIpucuEn = Mesafe; GIpucuSahip = this; }
		else if (Mesafe < GIpucuEn) { GIpucuEn = Mesafe; GIpucuSahip = this; }
	}
	bHedef = bYeniHedef;
	bKutuVar = bYeniKutuVar;
	// Çerçeve yumuşatma: ajite modda kamera titrerken çerçeve sallanmasın (düşük geçiren süzgeç; yeni hedefte anında oturur).
	if (bYeniKutuVar && PikselKutu.bIsValid)
	{
		const bool bAyniHedef = bGosterVar && Kutu.bIsValid && KutuKimlik == YeniIsim + YeniEylem;
		if (bAyniHedef)
		{
			const float K = 1.f - FMath::Exp(-9.f * FMath::Max(DeltaSn, 0.001f));
			Kutu.Min = FMath::Lerp(Kutu.Min, PikselKutu.Min, static_cast<double>(K));
			Kutu.Max = FMath::Lerp(Kutu.Max, PikselKutu.Max, static_cast<double>(K));
		}
		else
		{
			Kutu = PikselKutu;
		}
		bGosterVar = true;
		KutuKimlik = YeniIsim + YeniEylem;
	}
	else
	{
		bGosterVar = false;
		Kutu = PikselKutu;
	}
	Viewport = ViewportPiksel.X > 1.0 && ViewportPiksel.Y > 1.0 ? ViewportPiksel : FVector2D(1920.0, 1080.0);
	if (bYeniHedef)
	{
		Isim.Reset();   // 17.12: hiçbir nesnenin adı yazılmaz (yalnız tuş + eylem)
		Eylem = YeniEylem;
		Eylem.ReplaceInline(TEXT("Mühürle"), TEXT("Lanetle"), ESearchCase::IgnoreCase);   // 20.12: eski "mühür" sözcüğü oyunda artık "lanet"
		Tus = YeniTus;
	}
	// Yumuşak belirme (0.12 sn) ve kaybolma (0.18 sn)
	Alfa = FMath::Clamp(Alfa + (bYeniHedef ? 1.f / 0.12f : -1.f / 0.18f) * FMath::Max(DeltaSn, 0.f), 0.f, 1.f);
}

namespace
{
	FSlateFontInfo SiyahKenarliYazi(int32 Boyut, int32 Kenar, float Alfa)
	{
		FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle("Bold", Boyut);
		F.OutlineSettings.OutlineSize = Kenar;
		F.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, Alfa);
		return F;
	}

	void CizgiCiz(FSlateWindowElementList& L, int32 Layer, const FGeometry& G, const TArray<FVector2f>& Nokta, const FLinearColor& Renk, float Kalinlik)
	{
		FSlateDrawElement::MakeLines(L, Layer, G.ToPaintGeometry(), Nokta, ESlateDrawEffect::None, Renk, true, Kalinlik);
	}

	float YumusakAdim(float t)
	{
		t = FMath::Clamp(t, 0.f, 1.f);
		return t * t * (3.f - 2.f * t);
	}
}

int32 SEtkilesimIpucu::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Alfa <= 0.001f || EtkilesimIpucuYardim::MenuAcik(GWorld))
	{
		return LayerId;
	}
	// Başka bir ipucu daha yakın hedefi gösteriyorsa bu çizilmez (çift yazı olmasın).
	if (bHedef && GIpucuKare + 2 >= GFrameCounter && GIpucuSahip != this)
	{
		return LayerId;
	}
	const float A = YumusakAdim(Alfa);
	const FVector2f Yerel = AllottedGeometry.GetLocalSize();
	const FVector2f Orta = Yerel * 0.5f;
	int32 L = LayerId;

	// --- 1) Nisan (06.12 sade duzen, Pacify/Devour): ince gri halka + minik nokta; hedefe gelince halka sakince oturur.
	{
		const float Yaricap = 4.5f + 5.f * (1.f - A);
		TArray<FVector2f> Halka;
		for (int32 i = 0; i <= 24; ++i)
		{
			const float Aci = i * (2.f * PI / 24.f);
			Halka.Add(Orta + FVector2f(FMath::Cos(Aci), FMath::Sin(Aci)) * Yaricap);
		}
		CizgiCiz(OutDrawElements, L, AllottedGeometry, Halka, FLinearColor(0.f, 0.f, 0.f, 0.30f * A), 2.6f);
		CizgiCiz(OutDrawElements, L + 1, AllottedGeometry, Halka, FLinearColor(0.93f, 0.93f, 0.90f, 0.80f * A), 1.2f);
		TArray<FVector2f> Nokta;
		Nokta.Add(Orta + FVector2f(-0.5f, 0.f));
		Nokta.Add(Orta + FVector2f(0.5f, 0.f));
		CizgiCiz(OutDrawElements, L + 2, AllottedGeometry, Nokta, FLinearColor(0.93f, 0.93f, 0.90f, 0.9f * A), 2.f);
		L += 3;
	}

	// --- 2) Etiket: kutusuz, cerceveziz, SABIT konum (nisanin sagi); hedefi takip etmez, kayarak gelmez, yalniz solar/belirir.
	{
		TSharedRef<FSlateFontMeasure> Olcum = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		FSlateFontInfo IsimFont = FCoreStyle::GetDefaultFontStyle("Bold", 31);
		IsimFont.OutlineSettings.OutlineSize = 2;
		IsimFont.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f * A);
		FSlateFontInfo EylemFont = FCoreStyle::GetDefaultFontStyle("Regular", 24);
		EylemFont.OutlineSettings.OutlineSize = 2;
		EylemFont.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f * A);
		FSlateFontInfo TusFont = FCoreStyle::GetDefaultFontStyle("Bold", 26);
		TusFont.OutlineSettings.OutlineSize = 2;
		TusFont.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f * A);
		const FVector2f IsimBoy = FVector2f(Olcum->Measure(Isim, IsimFont));
		const FVector2f EylemBoy = FVector2f(Olcum->Measure(Eylem, EylemFont));
		const FVector2f TusYazi = FVector2f(Olcum->Measure(Tus, TusFont));
		const bool bIsim = !Isim.IsEmpty();
		const float SatirY = FMath::Max(TusYazi.Y, EylemBoy.Y);
		const float Toplam = (bIsim ? IsimBoy.Y + 4.f : 0.f) + SatirY;
		const float X0 = Orta.X + 26.f;
		float Y = Orta.Y - Toplam * 0.5f;
		if (bIsim)
		{
			FSlateDrawElement::MakeText(OutDrawElements, L, AllottedGeometry.ToPaintGeometry(IsimBoy, FSlateLayoutTransform(FVector2f(X0, Y))), Isim, IsimFont, ESlateDrawEffect::None, FLinearColor(0.96f, 0.95f, 0.92f, 0.95f * A));
			Y += IsimBoy.Y + 4.f;
		}
		float X = X0;
		if (!Tus.IsEmpty())
		{
			FSlateDrawElement::MakeText(OutDrawElements, L, AllottedGeometry.ToPaintGeometry(TusYazi, FSlateLayoutTransform(FVector2f(X, Y + (SatirY - TusYazi.Y) * 0.5f))), Tus, TusFont, ESlateDrawEffect::None, FLinearColor(0.98f, 0.80f, 0.45f, 0.95f * A));
			X += TusYazi.X + 8.f;
		}
		if (!Eylem.IsEmpty())
		{
			FSlateDrawElement::MakeText(OutDrawElements, L, AllottedGeometry.ToPaintGeometry(EylemBoy, FSlateLayoutTransform(FVector2f(X, Y + (SatirY - EylemBoy.Y) * 0.5f))), Eylem, EylemFont, ESlateDrawEffect::None, FLinearColor(0.88f, 0.87f, 0.84f, 0.90f * A));
		}
		L += 1;
	}

	return L;
}

// ---------------------------------------------------------------------------------------------

namespace
{
	/** Kutunun 8 köşesini kamera yakın düzlemiyle kırparak ekrana yansıtır ve dikdörtgene ekler. */
	void KoseleriEkle(APlayerController* PC, const FVector (&K)[8], FBox2D& Kutu)
	{
		static const int32 Kenar[12][2] = { {0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7} };
		FVector KamKonum;
		FRotator KamDon;
		PC->GetPlayerViewPoint(KamKonum, KamDon);
		const FVector Ileri = KamDon.Vector();
		const double Yakin = 8.0;
		auto Derinlik = [&](const FVector& P) { return FVector::DotProduct(P - KamKonum, Ileri); };
		auto Yansit = [&](const FVector& P)
		{
			FVector2D S;
			if (PC->ProjectWorldLocationToScreen(P, S, true))
			{
				Kutu += S;
			}
		};
		for (int32 e = 0; e < 12; ++e)
		{
			FVector A = K[Kenar[e][0]], B = K[Kenar[e][1]];
			const double dA = Derinlik(A), dB = Derinlik(B);
			if (dA < Yakin && dB < Yakin)
			{
				continue;
			}
			if (dA < Yakin)
			{
				A = FMath::Lerp(A, B, (Yakin - dA) / (dB - dA));
			}
			else if (dB < Yakin)
			{
				B = FMath::Lerp(B, A, (Yakin - dB) / (dA - dB));
			}
			Yansit(A);
			Yansit(B);
		}
	}
}

bool EtkilesimIpucuYardim::BilesenKutusu(APlayerController* PC, UPrimitiveComponent* Bilesen, FBox2D& Kutu)
{
	if (!PC || !Bilesen)
	{
		return false;
	}
	FVector K[8];
	if (const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(Bilesen); SM && SM->GetStaticMesh())
	{
		const FBox Yerel = SM->GetStaticMesh()->GetBoundingBox();
		const FTransform T = SM->GetComponentTransform();
		for (int32 i = 0; i < 8; ++i)
		{
			K[i] = T.TransformPosition(FVector((i & 1) ? Yerel.Max.X : Yerel.Min.X, (i & 2) ? Yerel.Max.Y : Yerel.Min.Y, (i & 4) ? Yerel.Max.Z : Yerel.Min.Z));
		}
	}
	else
	{
		const FBox B = Bilesen->Bounds.GetBox();
		for (int32 i = 0; i < 8; ++i)
		{
			K[i] = FVector((i & 1) ? B.Max.X : B.Min.X, (i & 2) ? B.Max.Y : B.Min.Y, (i & 4) ? B.Max.Z : B.Min.Z);
		}
	}
	KoseleriEkle(PC, K, Kutu);
	return Kutu.bIsValid;
}

bool EtkilesimIpucuYardim::AktorKutusu(APlayerController* PC, AActor* Aktor, FBox2D& Kutu)
{
	if (!PC || !Aktor)
	{
		return false;
	}
	TArray<UPrimitiveComponent*> Bilesenler;
	Aktor->GetComponents<UPrimitiveComponent>(Bilesenler);
	for (UPrimitiveComponent* B : Bilesenler)
	{
		if (!B || !B->IsVisible() || !(B->IsA<UStaticMeshComponent>() || B->IsA<USkeletalMeshComponent>()))
		{
			continue;
		}
		BilesenKutusu(PC, B, Kutu);
	}
	return Kutu.bIsValid;
}

AActor* EtkilesimIpucuYardim::LazerAktoru(APlayerController* PC, APawn* Pawn, float Menzil)
{
	if (!PC || !PC->GetWorld())
	{
		return nullptr;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	FCollisionQueryParams QP(SCENE_QUERY_STAT(EtkilesimLazer), false, Pawn);
	FHitResult V;
	if (PC->GetWorld()->LineTraceSingleByChannel(V, Goz, Goz + Bakis.Vector() * Menzil, ECC_Visibility, QP))
	{
		return V.GetActor();
	}
	return nullptr;
}

bool EtkilesimIpucuYardim::AktorEslesir(const AActor* A, const AActor* B)
{
	if (!A || !B)
	{
		return false;
	}
	return A == B || A->GetAttachParentActor() == B || B->GetAttachParentActor() == A || A->GetOwner() == B || B->GetOwner() == A;
}

bool EtkilesimIpucuYardim::BPHedefOku(APawn* Pawn, AActor*& Hedef, FString& Eylem, FString& Tus, bool& bGorunur)
{
	Hedef = nullptr;
	bGorunur = true;
	if (!Pawn)
	{
		return false;
	}
	for (UActorComponent* C : Pawn->GetComponents())
	{
		if (!C || !C->GetClass()->GetName().Contains(TEXT("EtkilesimVurgu")))
		{
			continue;
		}
		const UClass* K = C->GetClass();
		const FObjectProperty* HP = FindFProperty<FObjectProperty>(K, TEXT("Hedef"));
		Hedef = HP ? Cast<AActor>(HP->GetObjectPropertyValue_InContainer(C)) : nullptr;
		const FObjectProperty* WP = FindFProperty<FObjectProperty>(K, TEXT("Ipucu"));
		const UUserWidget* Eski = WP ? Cast<UUserWidget>(WP->GetObjectPropertyValue_InContainer(C)) : nullptr;
		bGorunur = !Eski || Eski->IsVisible();
		const FStrProperty* EP = FindFProperty<FStrProperty>(K, TEXT("EylemStr"));
		const FStrProperty* TP = FindFProperty<FStrProperty>(K, TEXT("TusStr"));
		Eylem = EP ? EP->GetPropertyValue_InContainer(C) : FString();
		Tus = TP ? TP->GetPropertyValue_InContainer(C) : FString();
		return Hedef != nullptr;
	}
	return false;
}

AActor* EtkilesimIpucuYardim::KapAnahtariBul(APlayerController* PC, APawn* Pawn, float Menzil)
{
	UWorld* W = PC ? PC->GetWorld() : nullptr;
	if (!W || !Pawn)
	{
		return nullptr;
	}
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	AActor* EnIyi = nullptr;
	double EnIyiKos = -2.0;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* K = *It;
		// 23.12: muhur (neckale) de dahil; yoksa cekmece/dolap/sandik icindeki muhur alinamiyordu.
		const FString Sinif = K ? K->GetClass()->GetName().ToLower() : FString();
		if (!Sinif.Contains(TEXT("bm_key")) && !Sinif.StartsWith(TEXT("neckale")))
		{
			continue;
		}
		const bool bKapli = AAnahtarDagitici::AnahtarKabi(K) != nullptr;
		if ((!bKapli && K->IsHidden()) || FVector::DistSquared(K->GetActorLocation(), Goz) > FMath::Square(Menzil + 100.0) || !HedefErisilebilir(PC, Pawn, K, Menzil))
		{
			continue;
		}
		const double Kos = FVector::DotProduct(Bakis.Vector(), (K->GetActorLocation() - Goz).GetSafeNormal());
		if (!bKapli && Kos < 0.97) { continue; }   // serbest anahtar (koltuk/masa/yer ustu): nisana ~14 derece yakin olmali
			if (Kos > EnIyiKos)
		{
			EnIyiKos = Kos;
			EnIyi = K;
		}
	}
	return EnIyi;
}

bool EtkilesimIpucuYardim::BPHedefiLazerleUyusmuyor(APawn* Pawn, float Menzil)
{
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	AActor* H = nullptr;
	FString E, T;
	bool bG = true;
	if (!PC || !BPHedefOku(Pawn, H, E, T, bG))
	{
		return false;   // Blueprint'in hedefi yok: engellenecek bir şey de yok
	}
	return !HedefErisilebilir(PC, Pawn, H, Menzil);
}

// Goz ile esya arasinda duvar/kapi/kat var mi? Mobilya toleransi bunlara uygulanmaz (duvar arkasindan alinmasin).
static bool ArayaYapiGiriyorMu(APlayerController* PC, APawn* Pawn, AActor* H, const AActor* Kap)
{
	const FBox HK = H->GetComponentsBoundingBox(true);
	const FVector Hedef = HK.IsValid ? HK.GetCenter() : H->GetActorLocation();
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	const double Uzak = FVector::Dist(Goz, Hedef);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EtkilesimYapiEngeli), true, Pawn);
	Q.AddIgnoredActor(H);
	if (Kap)
	{
		Q.AddIgnoredActor(Kap);
		if (const AActor* Ebv = Kap->GetAttachParentActor()) { Q.AddIgnoredActor(Ebv); }
	}
	for (int32 i = 0; i < 6; ++i)
	{
		FHitResult V;
		if (!PC->GetWorld()->LineTraceSingleByChannel(V, Goz, Hedef, ECC_Visibility, Q) || V.Distance >= Uzak - 3.0)
		{
			return false;
		}
		const UPrimitiveComponent* C = V.GetComponent();
		if (!C) { return false; }
		const FBox B = C->Bounds.GetBox();
		const FVector Boy = B.GetSize();
		const bool bKat = Boy.Z <= 40.0 && Boy.X >= 300.0 && Boy.Y >= 300.0;
		const bool bUzun = Boy.Z >= 180.0;
		const bool bInce = FMath::Min(Boy.X, Boy.Y) <= 40.0;
		// Uzun ve kalin nesne (dolap, kitaplik) esyayi icine aliyorsa engel sayilmaz.
		if (bKat || (bUzun && (bInce || !B.IsInside(Hedef))))
		{
			return true;
		}
		Q.AddIgnoredComponent(C);
	}
	return false;
}

bool EtkilesimIpucuYardim::HedefErisilebilir(APlayerController* PC, APawn* Pawn, AActor* H, float Menzil)
{
	if (!PC || !H || !PC->GetWorld())
	{
		return false;
	}
	AActor* Kap = AAnahtarDagitici::AnahtarKabi(H);
	if (!Kap)
	{
		FVector Goz;
		FRotator Bakis;
		PC->GetPlayerViewPoint(Goz, Bakis);
		const FString Sinif = H->GetClass()->GetName().ToLower();
		// Küçük eşyalar (anahtar, mühür): ince lazer yerine FENER KONİSİ — fenerin ışığı içindeyse etkileşilebilir.
		const bool bKucuk = Sinif.Contains(TEXT("bm_key")) || Sinif.Contains(TEXT("neckale")) || Sinif.Contains(TEXT("key")) || Sinif.Contains(TEXT("muhur"));
		const FBox Kutu = H->GetComponentsBoundingBox(true);
		if (bKucuk && Kutu.IsValid)
		{
			const FVector Yakin = Kutu.GetClosestPointTo(Goz);
			const FVector Yon = (Kutu.GetCenter() - Goz);
			const double Uzak = Yon.Size();
			if (Uzak > Menzil + 50.0)
			{
				return false;
			}
			const double Kos = FVector::DotProduct(Bakis.Vector(), Yon.GetSafeNormal());
			if (Kos < FMath::Cos(FMath::DegreesToRadians(17.0)) && FVector::DistSquared(Yakin, Goz) > FMath::Square(60.0))
			{
				return false;   // fener ışığının dışında
			}
			if (ArayaYapiGiriyorMu(PC, Pawn, H, nullptr))
			{
				return false;
			}
			// 23.12: gorunen gercek geometri (complex). Basit carpisma kutusu sisik mobilyada (yatak: silte 707, kutu 763)
			// ustundeki esya kutunun icinde kaliyor ve "arada engel var" sayiliyordu.
			FCollisionQueryParams KQ(SCENE_QUERY_STAT(EtkilesimFenerKoni), true, Pawn);
			KQ.AddIgnoredActor(H);
			FHitResult KV;
			if (PC->GetWorld()->LineTraceSingleByChannel(KV, Goz, Kutu.GetCenter(), ECC_Visibility, KQ) && KV.Distance < Uzak - 40.0 && !Kutu.ExpandBy(45.0).IsInside(KV.ImpactPoint))
			{
				return false;   // arada duvar/mobilya var
			}
			return true;
		}
		// Kapı, çekmece, dolap vb.: lazer. İç içe geçen komşu eşya ışını yutarsa, vuruş noktası hedefin kutusunun içindeyse yine geçerli.
		FCollisionQueryParams QP(SCENE_QUERY_STAT(EtkilesimLazerHedef), false, Pawn);
		FHitResult V;
		if (!PC->GetWorld()->LineTraceSingleByChannel(V, Goz, Goz + Bakis.Vector() * Menzil, ECC_Visibility, QP))
		{
			return false;
		}
		return AktorEslesir(V.GetActor(), H) || (Kutu.IsValid && Kutu.ExpandBy(10.0).IsInside(V.ImpactPoint));
	}
	// Kabın içindeki anahtar: kap kapalıysa alınamaz.
	const AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(PC);
	if (!M || !M->AktorAcikMi(Kap) || ArayaYapiGiriyorMu(PC, Pawn, H, Kap))
	{
		return false;
	}
	// Kap açık: lazer anahtara, kabın parçalarına ya da anahtarın hemen yakınındaki herhangi bir yüzeye değiyorsa tamam.
	FVector Goz;
	FRotator Bakis;
	PC->GetPlayerViewPoint(Goz, Bakis);
	// 01.12: açık çekmecedeki anahtar alınamıyordu (ince lazer çekmece kenarı/komşu parçaya değip 90 cm koşulunu kaçırıyordu).
	// Masadaki anahtar gibi FENER KONİSİ yeter: koni içinde, menzilde ve arada (kap ve parçaları hariç) engel yoksa.
	{
		const FBox KutuK = H->GetComponentsBoundingBox(true);
		if (KutuK.IsValid)
		{
			const FVector Yon = KutuK.GetCenter() - Goz;
			const double Uzak = Yon.Size();
			const double Kos = FVector::DotProduct(Bakis.Vector(), Yon.GetSafeNormal());
			if (Uzak <= Menzil + 50.0 && (Kos >= FMath::Cos(FMath::DegreesToRadians(20.0)) || FVector::DistSquared(KutuK.GetClosestPointTo(Goz), Goz) <= FMath::Square(60.0)))
			{
				FCollisionQueryParams KQ(SCENE_QUERY_STAT(EtkilesimKapKoni), true, Pawn);
				KQ.AddIgnoredActor(H);
				KQ.AddIgnoredActor(Kap);
				if (const AActor* Ebv = Kap->GetAttachParentActor()) { KQ.AddIgnoredActor(Ebv); }
				FHitResult KV;
				if (!PC->GetWorld()->LineTraceSingleByChannel(KV, Goz, KutuK.GetCenter(), ECC_Visibility, KQ) || KV.Distance >= Uzak - 25.0)
				{
					return true;
				}
			}
		}
	}
	FCollisionQueryParams QP(SCENE_QUERY_STAT(EtkilesimLazerKap), false, Pawn);
	FHitResult V;
	if (!PC->GetWorld()->LineTraceSingleByChannel(V, Goz, Goz + Bakis.Vector() * Menzil, ECC_Visibility, QP))
	{
		return false;
	}
	const AActor* Vurulan = V.GetActor();
	return AktorEslesir(Vurulan, H) || Vurulan == Kap || AktorEslesir(Vurulan, Kap)
		|| FVector::DistSquared(V.ImpactPoint, H->GetActorLocation()) <= FMath::Square(90.0);
}

// Tani: mahzen.anahtarkap -> her anahtar icin kap, acik mi, erisilebilir mi (oyuncu bakisina gore) log'a yazar.
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
static FAutoConsoleCommandWithWorldAndArgs GKomutAnahtarKap(TEXT("mahzen.anahtarkap"),
	TEXT("mahzen.anahtarkap: kaba konan anahtarlarin durumunu loga yazar."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		APlayerController* PC = W ? UGameplayStatics::GetPlayerController(W, 0) : nullptr;
		APawn* P = PC ? PC->GetPawn() : nullptr;
		if (!PC || !P)
		{
			UE_LOG(LogTemp, Warning, TEXT("anahtarkap: pc/pawn yok"));
			return;
		}
		const AMobilyaYoneticisi* M = AMobilyaYoneticisi::Bul(PC);
		FVector Goz; FRotator Bakis;
		PC->GetPlayerViewPoint(Goz, Bakis);
		int32 Toplam = 0, Kapli = 0;
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			AActor* K = *It;
			if (!K || !K->GetClass()->GetName().ToLower().Contains(TEXT("bm_key")))
			{
				continue;
			}
			++Toplam;
			AActor* Kap = AAnahtarDagitici::AnahtarKabi(K);
			if (!Kap) { continue; }
			++Kapli;
			const double Uzak = FVector::Dist(K->GetActorLocation(), Goz);
			UE_LOG(LogTemp, Warning, TEXT("anahtarkap: %s kap=%s acik=%d uzak=%.0f erisilebilir=%d"), *K->GetName(), *Kap->GetName(),
				M ? (int32)M->AktorAcikMi(Kap) : -1, Uzak, (int32)EtkilesimIpucuYardim::HedefErisilebilir(PC, P, K, 250.f));
		}
		UE_LOG(LogTemp, Warning, TEXT("anahtarkap: toplam bm_key=%d kapli=%d yonetici=%d bulunan=%s"), Toplam, Kapli, M ? 1 : 0,
			*GetNameSafe(EtkilesimIpucuYardim::KapAnahtariBul(PC, P, 250.f)));
	}));