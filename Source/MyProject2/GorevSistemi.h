#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GorevSistemi.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class SWidget;
class UMaterialInterface;
class USoundBase;

/**
 * ODA GÖREVLERİ — ortak mekanizma altyapısı.
 *
 *  - AGorevYoneticisi : dünyada tek, sunucuda yetkili, her şey replike. Görev bayrakları, ortak görev eşyaları,
 *                       Notlar defteri, oyun başında tohumla üretilen şifreler, ekrandaki ipucu/geri bildirim yazısı.
 *  - AGorevNesnesi    : haritaya yerleştirilen etkileşimli parça (düğme, kol, kadran, yuva, eşya, sayaç, okunur not).
 *                       Mantık "bayrak" ile kurulur: bir nesne GerekenBayraklar tamamsa çalışır, bitince VerilenBayrak verir.
 *                       Böylece bir oda görevi (ve odalar arası bağ) kodsuz, yalnız bayrak adlarıyla tanımlanır.
 *
 * Tuş: F (NotKapi) → UTusYonlendirici → AGorevYoneticisi::YerelTusla → UEtkilesimSunucu::GorevKullan (RPC) → SunucuKullan.
 */

UENUM(BlueprintType)
enum class EGorevTuru : uint8
{
	Dugme       UMETA(DisplayName = "Dugme / Salter (ac-kapa)"),
	Kol         UMETA(DisplayName = "Kol (tek seferlik cevirme)"),
	Kadran      UMETA(DisplayName = "Kadran (her basista bir konum)"),
	EsyaAl      UMETA(DisplayName = "Esya al (ortak gorev cantasina)"),
	EsyaYuvasi  UMETA(DisplayName = "Esya yuvasi (esya gerekir)"),
	Sayac       UMETA(DisplayName = "Sayac (N kez bas / cek)"),
	Okunur      UMETA(DisplayName = "Okunur (not / ipucu)"),
	Kilit       UMETA(DisplayName = "Kilit (tuslu sifre paneli, rakamlari klavyeden gir)"),
	Basili      UMETA(DisplayName = "Basili tut (cevirme/cekme/silme, ilerleme cubugu)"),
	Gizli       UMETA(DisplayName = "Gizli yazi (fener isigini tutunca ortaya cikar)")
};

USTRUCT()
struct FGorevKodu
{
	GENERATED_BODY()

	UPROPERTY() FString Ad;
	UPROPERTY() FString Deger;
};

/** Görev tablosundaki bir adım (envanterdeki GÖREVLER sayfası bayrağa bakarak ✓ koyar). */
struct FGorevAdimi
{
	const TCHAR* Bayrak;
	const TCHAR* Metin;
	const TCHAR* Ipucu;   // "şimdi ne yapmalıyım" cümlesi
};

/** Görev çantasındaki eşyanın oyuncuya görünen adı, nerede bulunduğu ve nereye götürüleceği. */
struct FGorevEsyaBilgisi
{
	const TCHAR* Id;
	const TCHAR* Ad;
	const TCHAR* Nerede;
	const TCHAR* Nereye;
};

/** Bir odanın görevi: başlık, tek cümle özet, adımlar. Son adımın bayrağı görevin tamam bayrağıdır. */
struct FGorevTanimi
{
	const TCHAR* Oda;
	const TCHAR* Baslik;
	const TCHAR* Ozet;
	TArray<FGorevAdimi> Adimlar;
};

UCLASS()
class MYPROJECT2_API AGorevNesnesi : public AActor
{
	GENERATED_BODY()

public:
	AGorevNesnesi();

	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Sunucuda: nesne kullanıldı. Etkileşen pawn menzilde mi denetimi çağıran tarafta yapılır. */
	void SunucuKullan(APawn* Kim);

	/** Sunucuda: Kilit paneline girilen şifre doğru mu; doğruysa görevi ilerletir. */
	void SunucuKodGir(APawn* Kim, const FString& Kod);

	/** Yerel: basılı tutma ilerlemesi (0..1); <0 = yok. Basili nesnenin çevirme/çekme animasyonunu sürer. */
	float YerelIlerleme = -1.f;

	/** Yerel nişan için: şu an etkileşilebilir mi (alınmış eşya / bitmiş tek seferlik değil). */
	bool Etkilesilebilir() const;

	/** Ekranda gösterilecek ipucu satırı: "[F] Sigortayı tak". */
	FString IpucuSatiri() const;

	/** Yalnız eylem metni ("Al", "Kolu çevir"...). */
	FString EylemMetni() const;

	/** Bu nesne için gereken tuşun adı (Ayarlar'daki gerçek tuş): okunur=Not/Kapı tuşu, gizli yazı=Fener tuşu, diğerleri=Etkileşim tuşu. */
	FString GerekenTus() const;

	UStaticMeshComponent* GovdeBilesen() const { return Govde; }

	// ---------------- ayarlar (haritada örnek başına düzenlenir) ----------------

	/** Benzersiz ad, günlükte ve bayrakta kullanılır: "depo.sigorta_kutusu". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev")
	FName Kimlik;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev")
	FText Isim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev")
	EGorevTuru Tur = EGorevTuru::Dugme;

	/** Ekranda "[F] <Eylem>" olarak görünür (ör. "Sigortayı tak", "Kolu çevir"). Boşsa türe göre varsayılan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev")
	FText Eylem;

	/** Bu bayrakların HEPSİ verilmişse çalışır; değilse HataMesaji gösterilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	TArray<FName> GerekenBayraklar;

	/** EsyaYuvasi: oyuncunun ortak görev çantasında bulunması gereken eşya. Kullanılınca çantadan düşer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	FName GerekenEsya;

	/** EsyaAl: çantaya eklenen eşya. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	FName VerilenEsya;

	/** Tamamlanınca verilen bayrak. Kadranda: doğru konumdayken var, değilken yok. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	FName VerilenBayrak;

	/** Doluysa: bu bayrak verilene kadar nesne GİZLİ ve etkileşilemez (görev ödülü eşyaları sonradan "belirir"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	FName GorunurBayrak;

	bool bGorunurDurum = true;

	/** "ofis.telsiz*" kimlikli nesneler için prosedürel el telsizi (gövde + pil + anten + düğmeler + ızgara); parçalar Kok'e bağlı. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> TelsizParcalari;
	void TelsizKur();
	void TelsizGorunur(bool bGorunur);

	/** Sayac: gereken basış sayısı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik", meta = (ClampMin = "1"))
	int32 GerekliBasis = 3;

	/** Basili: tutma süresi (sn). Gizli: fener ışığının üstünde kalma süresi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik", meta = (ClampMin = "0.3"))
	float BasiliSure = 1.5f;

	/** Kadran: konum sayısı (0..N-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik", meta = (ClampMin = "2"))
	int32 KadranKonumSayisi = 10;

	/** Kadran: doğru konum, KodAdi boşsa bu sayı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	int32 KadranHedef = 0;

	/** Kadran: doğru konum, oyun başında üretilen şifrenin KodHane'inci hanesi (0'dan). Boşsa KadranHedef. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik")
	FString KodAdi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik", meta = (ClampMin = "0"))
	int32 KodHane = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Mantik", meta = (ClampMin = "1", ClampMax = "8"))
	int32 KodUzunlugu = 4;

	/** Kullanılınca Notlar defterine eklenen metin. "{kod:Ad:Uzunluk}" şifreyle yer değiştirir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Geri bildirim", meta = (MultiLine = "true"))
	FString NotMetni;

	/** Çalışmayınca gösterilen neden ("Elektrik yok." gibi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Geri bildirim")
	FString HataMesaji = TEXT("Henüz çalışmıyor.");

	/** Gereken eşya yoksa gösterilen yazı (EsyaYuvasi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Geri bildirim")
	FString EsyaYokMesaji = TEXT("Buraya bir şey eksik.");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Geri bildirim")
	FString BasariMesaji;

	// ---------------- görünüm / animasyon ----------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	TObjectPtr<UMaterialInterface> Materyal;

	/** Gövdenin ölçeği ve yerel dönüşü/konumu (mesh'in orijin/yön farkını düzeltmek için). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FVector GovdeOlcegi = FVector(1.0, 1.0, 1.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FRotator GovdeDonusu = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FVector GovdeKonumu = FVector::ZeroVector;

	/** Yuva/tencere/sunak gibi nesnelerde: eşya yerleştirilince (Durum > 0) görünen model (yerleştirilen şey). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	TObjectPtr<UStaticMesh> DoluMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FVector DoluKonum = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FRotator DoluDonus = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	FVector DoluOlcek = FVector(1.0, 1.0, 1.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	TObjectPtr<UMaterialInterface> DoluMateryal;

	/** Açık/tamam konumundaki yerel kayma (cm). Kadranda kullanılmaz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Animasyon")
	FVector KaymaOtele = FVector::ZeroVector;

	/** Açık/tamam konumundaki yerel dönüş. Kadranda: her konum için eklenen dönüş. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Animasyon")
	FRotator DonusOtele = FRotator::ZeroRotator;

	/** Dönüşün merkezi: gövde başlangıç konumuna göre (Kök uzayında) kayma. 0 = gövdenin kendi orijini. Menteşe için kenara koy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Animasyon")
	FVector DonusMerkeziOtele = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Animasyon", meta = (ClampMin = "0.05"))
	float AnimasyonSuresi = 0.6f;

	/** Ses (boşsa /Game/Audio/Mobilya/Mob_Metal_Ac_1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev|Gorunum")
	TObjectPtr<USoundBase> Ses;

	/** Anlık durum: Dugme/Kol 0-1, Kadran konum, Sayac basış sayısı, EsyaAl/EsyaYuvasi 0-1. */
	UPROPERTY(ReplicatedUsing = OnRep_Durum, VisibleAnywhere, BlueprintReadOnly, Category = "Gorev")
	int32 Durum = 0;

private:
	UFUNCTION()
	void OnRep_Durum();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastGeriBildirim(const FString& Mesaj, bool bBasarili);

	void Bildir(const FString& Mesaj, bool bBasarili);
	void Bitir();
	void GorunumuUygula(bool bAnimasyonsuz);
	float HedefOran() const;
	int32 KadranHedefi() const;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Kok;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Govde;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DoluGovde;

	/** Yuvaya eşya oturunca kısa kıvılcım, sonra yuvada sönük yeşil LED (yalnız EsyaYuvasi). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UPointLightComponent> ParlamaIsigi;

	int32 OncekiDurum = 0;
	double DoluAnimBaslangic = -100.0;
	double AlmaAnimBaslangic = -100.0;
	bool bAlmaAktif = false;
	TWeakObjectPtr<class AGorevYoneticisi> YoneticiOnbellek;

	FVector BaslangicKonum = FVector::ZeroVector;
	FQuat BaslangicDonus = FQuat::Identity;
	float Oran = 0.f;
	bool bBaslangicAlindi = false;
};

/** Elektrikle çalışan ışık aktörü mü (elektrik kesintisi ve sürprizler için). */
bool GorevElektrikIsigiMi(const AActor* A);
/** Elektrik tam çalışıyor mu (yönetici yoksa true döner: ışıklar dokunulmadan kalsın). */
bool GorevElektrikVarMi(const UObject* Dunya);
/** Elektrik için kapatılan bir ışığın ÖZGÜN şiddeti (kayıtlıysa true). */
bool GorevElektrikHedefOku(const class ULightComponent* L, float& Hedef);

UCLASS()
class MYPROJECT2_API AGorevYoneticisi : public AActor
{
	GENERATED_BODY()

public:
	AGorevYoneticisi();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Sebep) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Dünyada yoksa kurar (yalnız sunucu/yerel; AnaMenu'de çağrılmaz). */
	static AGorevYoneticisi* Kur(UWorld* Dunya);
	static AGorevYoneticisi* Bul(const UObject* DunyaBaglami);

	// ---- bayraklar (sunucuda yazılır, herkeste okunur) ----
	void BayrakVer(FName Bayrak);
	void BayrakAl(FName Bayrak);
	bool BayrakVar(FName Bayrak) const { return Bayraklar.Contains(Bayrak); }
	int32 TohumOku() const { return Tohum; }

	/** Elektrik şu an TAM çalışıyor mu: depo.tamam + açılış sekansı bitti + geçici kesinti (sürpriz) yok. Işık/emissive yöneten sistemler bunu kullanır. */
	bool ElektrikTamam() const;
	/** Sürpriz: ışıkları Sure sn (+0.6 sn titreyerek dönüş) kes; bu sürede diğer ışık sistemleri müdahale etmez. */
	void ElektrikKesintisi(float Sure);

	// ---- ortak görev çantası ----
	void EsyaEkle(FName Esya);
	bool EsyaCikar(FName Esya);
	bool EsyaVar(FName Esya) const { return Esyalar.Contains(Esya); }
	const TArray<FName>& EsyalariOku() const { return Esyalar; }

	// ---- Notlar defteri ----
	void NotEkle(const FString& Metin);
	const TArray<FString>& NotlariOku() const { return Notlar; }

	/** Oyun başında tohumla üretilen şifre ("guvenlik", 4 → "5071"). Aynı oyunda hep aynı. Yalnız sunucuda üretir. */
	FString KodAl(const FString& Ad, int32 Uzunluk);

	/** "{kod:Ad:Uzunluk}" yer tutucularını şifreyle değiştirir. */
	FString MetniCoz(const FString& Metin);

	/** Ekranda bir geri bildirim satırı gösterir (yalnız yerel). */
	void YerelMesaj(const FString& Mesaj, bool bBasarili);

	/** Okuma paneli (not/günlük/kayıt): kağıt kart, tuşla kapanır; panel açıkken hareket/bakış kilitli. */
	void NotPaneliAc(const FString& Baslik, const FString& Metin);
	void NotPaneliKapat();

	// ---- yerel oyuncu ----
	/** Yerel oyuncunun nişan aldığı etkileşilebilir görev nesnesi. */
	static AGorevNesnesi* NisanAlinan(const APawn* Pawn);

	/** F tuşu: nişanda görev nesnesi varsa kullanımını sunucuya gönderir; kullanıldıysa true. */
	static bool YerelTusla(APawn* Pawn);
	/** Tuş bırakıldı (basılı tutma iptal/bitiş). */
	static void YerelBirak(APawn* Pawn);
	/** Kilit panelinden Enter: kodu sunucuya gönderir. */
	void KilitKodGonder(const FString& Kod);
	static bool YerelHedefVar(APawn* Pawn);

	/** Test/denetim: yerel oyuncunun şu an nişan aldığı görev nesnesinin kimliği (yoksa boş). */
	UFUNCTION(BlueprintCallable, Category = "Gorev")
	FString NisanKimligiOku() const;

	/** Görev tablosu: her odanın başlığı ve adımları. */
	static const TArray<FGorevTanimi>& Tablo();

	/** Çanta eşyası bilgisi (yoksa null). */
	static const FGorevEsyaBilgisi* EsyaBilgisi(FName Id);

	/** Ekranın solundaki "AMAÇ" metni: bulunduğun odanın, değilse sıradaki görevin ilk eksik adımı. */
	FString AmacMetni(const APawn* Pawn) const;

	/** Görevin tamam bayrağı (son adımın bayrağı). */
	static FName TamamBayragi(const FGorevTanimi& T);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gorev")
	float EtkilesimMenzili = 150.f;

private:
	void IpucuKur();
	void IpucuKaldir();

	UPROPERTY(Replicated)
	TArray<FName> Bayraklar;

	UPROPERTY(Replicated)
	TArray<FName> Esyalar;

	UPROPERTY(Replicated)
	TArray<FString> Notlar;

	UPROPERTY(Replicated)
	TArray<FGorevKodu> Kodlar;

	UPROPERTY(Replicated)
	int32 Tohum = 0;

	FName SonNisanKimligi;
	TSharedPtr<SWidget> IpucuWidget;
	TSharedPtr<SWidget> AmacWidget;
	TSharedPtr<SWidget> IlerlemeWidget;
	TSharedPtr<SWidget> KilitWidget;
	/** Panel açıkken tuşları odaktan bağımsız yakalayan Slate ön işleyicisi. */
	TSharedPtr<class IInputProcessor> KilitGirdi;
	TSharedPtr<SWidget> NotWidget;
	double NotAcilisZamani = 0.0;
	/** Okuma paneli kaynakları: kağıt dokusu ve el yazısı fontu (GC'den korunur). */
	UPROPERTY(Transient)
	TObjectPtr<class UTexture2D> NotKagitDoku;
	UPROPERTY(Transient)
	TObjectPtr<class UFont> NotFont;
	TSharedPtr<struct FSlateBrush> NotKagitFircasi;
	TSharedPtr<class IInputProcessor> NotGirdi;
	TWeakObjectPtr<AGorevNesnesi> KilitNesne;
	double KilitGonderZamani = -1.0;
	TWeakObjectPtr<AGorevNesnesi> TutNesne;
	float TutSure = 0.f;
	bool bTusBasili = false;
	TWeakObjectPtr<AGorevNesnesi> GizliNesne;
	float GizliSure = 0.f;
	FText IlerlemeYazisi;
	void KilitAc(AGorevNesnesi* N);
	void KilitKapat();

	TSharedPtr<class SEtkilesimIpucu> CerceveWidget;
	FText AmacYazisi;
	double SonAmacZamani = 0.0;
	float OynanisSuresi = 0.f;
	bool bBaslangicMesaji = false;
	FText IpucuYazisi;
	FText MesajYazisi;
	FLinearColor MesajRengi = FLinearColor::White;
	double MesajBitisi = 0.0;

	// --- görünüm cilası (21.11): amaç parlaması, görev kartı, sayaç animasyonu, elektrik geldi sekansı, not paneli solması ---
	FString SonAmacMetni;
	double AmacDegisimZamani = -100.0;
	TSet<FString> BitenOdalar;
	bool bBitenHazir = false;
	double SayacZamani = -100.0;
	TSharedPtr<SWidget> KartWidget;
	TSharedPtr<SWidget> ElektrikWidget;
	TSharedPtr<SWidget> FlashWidget;
	FText KartBaslik;
	FText KartAlt;
	double KartZamani = -100.0;
	double FlashZamani = -100.0;
	FLinearColor FlashRengi = FLinearColor(1.f, 0.8f, 0.4f);
	TSharedPtr<SWidget> NotSoluyor;
	TSharedPtr<SWidget> NotArka;
	double NotKapanisZamani = -100.0;
	float IlerlemeOrani = 0.f;
	bool bElektrikOnceki = false;
	bool bElektrikHazir = false;
	double ElektrikBaslangic = -100.0;
	struct FElektrikIsigi
	{
		TWeakObjectPtr<class ULightComponent> Bilesen;
		float Hedef = 0.f;
		float Gecikme = 0.f;
		bool bPatlar = false;
	};
	TArray<FElektrikIsigi> ElektrikIsiklari;
	/** Koridor/hol ışıkları (elektrik gelene kadar kapalı tutulur, depo.tamam ile dalga halinde yanar). Hedef = özgün şiddet. */
	TArray<FElektrikIsigi> KoridorIsiklari;
	void KoridorIsiklariHazirla(bool bKapat);
	/** Elektrikle çalışan emissive lamba/ekran mesh bileşenleri: elektrik yokken karartılır (Lumen yansıtmasın), gelince özgün materyale döner. */
	struct FElektrikMesh
	{
		TWeakObjectPtr<class UMeshComponent> Bilesen;
		TArray<TWeakObjectPtr<class UMaterialInterface>> Orijinal;
	};
	TArray<FElektrikMesh> ElektrikMeshleri;
	bool bMeshKapali = false;
	double MeshGeriZamani = -1.0;
	double ElektrikKesikBitis = 0.0;
	bool bElektrikDogrula = false;   // sekans bitince bir kez: ışık/mesh özgün değerinde mi
	double ElektrikDogrulaZamani = 0.0;
	int32 ElektrikDiagSayac = 0;
	void MeshleriKapat();
	void MeshleriAc(bool bTitreyerek);
	void KartGoster(const FString& Baslik, const FString& Alt, bool bFlas);
	void ElektrikBaslat(APawn* Pawn);
	void CilaYurut(APawn* Pawn, float DeltaSeconds);
	void CilaWidgetKaldir();
	int32 SonBayrakSayisi = -1;
	double SonIlerlemeZamani = 0.0;
	bool bTakilmaIpucuVerildi = false;
};
