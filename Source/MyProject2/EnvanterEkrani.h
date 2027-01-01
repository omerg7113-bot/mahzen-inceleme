#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "HaritaEkrani.h"
#include "EnvanterEkrani.generated.h"

class UTextBlock;
class UVerticalBox;
class UHorizontalBox;
class UBorder;
class UCanvasPanel;
class UScrollBox;

/** Envanter açıkken dinlenen tuşlar (TusYonlendirici bağlar). */
UENUM()
enum class EEnvanterTusu : uint8
{
	Sol,        // önceki / sonraki sekme
	Sag,
	Yukari,
	Asagi,
	KatDegis,   // Tab: planda 1. kat <-> 2. kat
	Kullan,     // E / F: seçili sarf eşyasını (pil, çakmak gazı, panzehir) kullanır ve ekranı kapatır
	Sayi1,      // planda 1. kat
	Sayi2       // planda 2. kat
};

/** Kodla çizilen tek simge (EnvanterSimgeCiz). */
UCLASS()
class MYPROJECT2_API UOdaSimgesi : public UUserWidget
{
	GENERATED_BODY()

public:
	EEnvanterSimge Simge = EEnvanterSimge::Bos;
	FLinearColor Renk = FLinearColor::White;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Kirpma, FSlateWindowElementList& Cikti,
		int32 Katman, const FWidgetStyle& Stil, bool bEtkin) const override;
};

/**
 * Envanter ekranı (WBP_MyInventory'nin C++ ebeveyni; Blueprint'teki eski sütunlar gizlenir, ekran kodla kurulur).
 *
 *   üst   : sekmeler (ODALAR / ÇANTA), lanetlenen oda sayısı, çakmak gazı / fener / can, "SIRADAKİ ADIM"
 *   sol   : ODALAR'da o katın odaları, ÇANTA'da eşyalar (eşya, lanet, anahtar grupları)
 *   orta  : kat planı; odalar listedekiyle aynı renk ve simgeyle boyanır
 *   sağ   : seçilenin ayrıntısı: ne durumda, ne yapmalı, hangi tuş
 *
 * Klavye ve fareyle kullanılır. Kare başına iş çekirdek tiklayıcıda (gerçek zaman): Blueprint'inde Event Tick olmayan
 * widget'ın NativeTick'i çalışmıyor ve tek oyunculuda envanter dünya zamanını donduruyor.
 */
UCLASS()
class MYPROJECT2_API UEnvanterEkrani : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Açıldıktan sonraki 0,35 sn'de gelen kaldırma isteği yok sayılır (envanteri açan tuş basışı Blueprint'te aynı anda kapatıyordu). */
	virtual void RemoveFromParent() override;

	/** Açık envanteri kapatır (Blueprint'teki "Envanter Kapandı" olayını da çalıştırır). Açık değilse false. */
	static bool Kapat();

	/** Açık ve ekranda olan envanter, yoksa null. */
	static UEnvanterEkrani* Aktif();

	/** Envanter açıksa tuşu işler (true = işlendi). */
	static bool TusGirdi(EEnvanterTusu Tus);

	/** Envanter açıksa seçili eşyayı fırlatır; açıksa (liste boş olsa da) true döner, G'yi tüketmek için. */
	static bool SecileniBirak(APawn* Pawn);

	/** Sarf eşyası türü: 0 değil, 1 çakmak, 2 çakmak gazı, 3 fener pili, 4 panzehir. Ad "Çakmak (3)" gibi ek taşıyabilir. */
	static int32 SarfTuru(const FString& Ad);

	/** Test için (ct.durum): sayfa=4 ODALAR (bütün odalar, A/L durumu), sayfa=0 ÇANTA (ad*adet, seçili '!'). Hiçbir şey değiştirmez. */
	static FString SatirDokumu();

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Olay) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& Geo, const FPointerEvent& Olay) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geo, const FPointerEvent& Olay) override;

private:
	struct FOda
	{
		FPlanOda Plan;             // kimlik, ad, renk durumu, planda yazan kısa durum
		int32 Kat = 1;
		int32 AnahtarDurum = 0;    // 0 sende yok, 1 sende, 2 kapı açıldı
		int32 LanetDurum = 0;      // 0 sende yok, 1 sende, 2 oda lanetlendi
		bool bAskida = false;      // lanet askıya asılmış, henüz yanmıyor
		FString AnahtarAdi;
		FString LanetAdi;
		FString AnahtarKimde;      // co-op: arkadaşının çantasındaysa adı
		FString LanetKimde;
		FString Durum;             // listede adın altındaki satır
	};

	struct FEsya
	{
		FString Ad;                // çantadaki ham ad
		FString Gosterim;
		FString Alt;               // adın altındaki satır
		FString OdaKimligi;        // anahtar / lanet hangi odanın
		int32 Kat = 0;
		int32 Grup = 0;            // 0 eşya, 1 lanet, 2 anahtar
		int32 Sarf = 0;            // SarfTuru
		int32 Adet = 1;
	};

	/** Tıklanabilir alan; farenin altındaki alan her olayda geometriyle bulunur. */
	struct FTiklanan
	{
		TWeakObjectPtr<UWidget> Alan;
		TFunction<void()> Is;
	};

	bool Tikla(float DeltaTime);
	void Kur();
	void Yenile(bool bZorla);
	void OdalariOku(const TArray<FString>& Canta);
	void EsyalariOku(const TArray<FString>& Canta);
	void SiradakiAdim();
	void UstSeritYenile();
	void ListeKur();
	void DetayKur();
	void OdaDetayi(const FOda& O);
	void EsyaDetayi(const FEsya& E);
	void TusIsle(EEnvanterTusu Tus);
	void OdaSec(const FString& Kimlik);
	void EsyaSec(int32 No);
	void SayfaSec(int32 Yeni);
	void KatSec(int32 Yeni);
	void SeciliyiBirak(APawn* Pawn);
	void SeciliyiKullan();
	void ImlecAyarla(bool bAc);
	const FOda* OdaBul(const FString& Kimlik) const;

	UTextBlock* Yazi(const FString& Metin, int32 Boyut, const FLinearColor& Renk, bool bKalin = false, bool bSar = false) const;
	UTextBlock* Baslik(const FString& Metin, int32 Boyut) const;
	UWidget* SimgeKur(EEnvanterSimge Simge, float Boyut, const FLinearColor& Renk) const;
	UBorder* SatirKur(EEnvanterSimge Simge, const FLinearColor& SimgeRenk, const FString& Ad, const FString& Alt, const FLinearColor& AltRenk, bool bSoluk, bool bSecili) const;
	UWidget* TusKutusu(const FString& Tus, const FString& Ad, bool bVurgulu) const;

	FTSTicker::FDelegateHandle TikTutamaci;
	bool bKuruldu = false;
	bool bKapatmaIzni = false;       // Kapat() çağırırken korumayı atlar
	bool bImlecBizde = false;
	bool bGorunumeKaydir = false;    // klavyeyle seçim değişti: satırı görünür yap
	double AcilmaZamani = -100.0;

	int32 Sayfa = 4;                 // 4 ODALAR, 0 ÇANTA (test numaraları)
	int32 Kat = 1;                   // listede ve planda gösterilen kat
	int32 OyuncuKati = 1;
	FString SeciliOda;               // oda kimliği
	int32 SeciliEsya = 0;
	FString UzerindeOda;

	TArray<FOda> Odalar;
	TArray<FEsya> Esyalar;
	int32 GizliAnahtar = 0;          // kapısını açmış, listelenmeyen anahtar sayısı
	int32 Gaz = 0;                   // çantadaki çakmakların toplam yakma hakkı
	bool bCakmakVar = false;
	bool bGazVar = false;
	FString Adim;                    // "SIRADAKİ ADIM" metni
	FString AdimOdasi;
	FString Ipucu;                   // son notlar
	FString SonImza;

	// Fırlatma yanıtı ağdan gelene kadar o eşya listeden gizlenir.
	FString BirakilanAd;
	int32 BirakmaOncesiSayi = -1;
	double BirakmaZamani = 0.0;

	TArray<FTiklanan> SabitAlanlar;  // sekmeler, kat düğmeleri
	TArray<FTiklanan> Alanlar;       // satırlar, ayrıntı düğmeleri (her kurulumda yenilenir)
	TWeakObjectPtr<UBorder> UzerindeSatir;

	UPROPERTY(Transient) TObjectPtr<UObject> BaslikFontu;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> PnlSatirlar;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> KaydirmaKutusu;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> PnlDetay;
	UPROPERTY(Transient) TObjectPtr<UKatPlaniWidget> KatPlani;
	UPROPERTY(Transient) TObjectPtr<UBorder> BrdSekme[2];
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtSekme[2];
	UPROPERTY(Transient) TObjectPtr<UBorder> BrdKat[2];
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtKat[2];
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtListeBaslik;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtIlerleme;
	UPROPERTY(Transient) TObjectPtr<UBorder> BrdIlerleme;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtGaz;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtPil;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtCan;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TxtAdim;
};
