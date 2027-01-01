#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnahtarDagitici.generated.h"

/** Haritadaki odalar. Sıra önemsiz; graf aşağıda kurulur. */
UENUM(BlueprintType)
enum class EMahzenOda : uint8
{
	Koridor     UMETA(DisplayName = "Koridor"),
	CocukOdasi  UMETA(DisplayName = "Çocuk Odası"),
	YatakOdasi  UMETA(DisplayName = "Yatak Odası"),
	Ofis        UMETA(DisplayName = "Ofis"),
	Lavabo      UMETA(DisplayName = "Lavabo"),
	Merdiven    UMETA(DisplayName = "Merdiven"),
	Mutfak      UMETA(DisplayName = "Mutfak"),
	Tapinak     UMETA(DisplayName = "Tapınak"),
	Kutuphane   UMETA(DisplayName = "Kütüphane"),
	Salon       UMETA(DisplayName = "Salon"),
	Depo        UMETA(DisplayName = "Depo"),
	ODA_SAYISI  UMETA(Hidden)
};

/**
 * Oda anahtarlarını SOFTLOCK ÜRETMEYECEK şekilde rastgele dağıtır.
 *
 * Neden gerekli: mevcut sistemde oda anahtarları `AnahtarKatman|2` (1. kat) ve
 * `|3` (2. kat) gruplarına doğuyor; bu gruplar X 608..2527, Y 874..3567 ile
 * KATIN TAMAMINI kapsıyor, yani kilitli odaların içini de. Dolayısıyla
 * "depo anahtarı salonda, salon anahtarı depoda" durumu üretilebiliyor ve
 * oyun bitirilemez hale geliyor.
 *
 * Çözüm: anahtarlar yalnızca KİMLİĞİ BİLİNEN bölgelere konur — serbest alan
 * (`AnahtarKatman|1`, giriş/koridor) ve 20 odaya özel grup (`|101..|120`).
 * Yerleştirme sırası "ileri erişilebilirlik" kuralını izler:
 *
 *   Her anahtar, YALNIZCA o ana kadar yerleştirilmiş anahtarlarla ulaşılabilen
 *   bir bölgeye konur.
 *
 * Bu bir değişmez (invariant): oyuncu anahtarları yerleştirme sırasıyla
 * toplayabilir, dolayısıyla zincir hiçbir noktada kopmaz. Kilitlenme
 * matematiksel olarak imkânsız hale gelir; rastgelelik korunur.
 *
 * Çalışma anı: `PostInitializeComponents`. Unreal önce TÜM aktörlerin
 * PostInitializeComponents'ini çağırıp BeginPlay'leri sonra dağıttığı için,
 * `bm_key` kendi ışınlanmasını yapmadan önce `KatmanNo`'su yazılmış olur.
 * Böylece Blueprint'e dokunmaya ve BeginPlay sırasına bel bağlamaya gerek kalmaz.
 */
UCLASS()
class MYPROJECT2_API AAnahtarDagitici : public AActor
{
	GENERATED_BODY()

public:
	AAnahtarDagitici();

	/** Kapatılırsa dağıtım hiç çalışmaz, anahtarlar editördeki KatmanNo'suyla doğar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mahzen|Dagitim")
	bool bEtkin = true;

	/**
	 * 0 = her oyunda farklı. Sıfırdan farklıysa sabit tohum: aynı dağılım
	 * tekrar üretilir (hata ayıklama ve "şu dağılımı bir daha oynat" için).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mahzen|Dagitim")
	int32 Tohum = 0;

	/** Serbest alan (giriş + koridor) anahtar noktalarının katman numarası. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mahzen|Dagitim")
	int32 SerbestKatman = 1;

	/** 1. kat oda gruplarının başlangıcı: 101..110 sırası OdaSirasi ile eşleşir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mahzen|Dagitim")
	int32 Kat1GrupBaslangic = 101;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mahzen|Dagitim")
	int32 Kat2GrupBaslangic = 111;

	/**
	 * Bir oda grubunda bu kadar nokta boş kalmadıysa oraya oda anahtarı koyma.
	 * Kasa anahtarları aynı gruplardan nokta tükettiği için pay bırakıyoruz
	 * (bazı gruplarda yalnızca 3 nokta var).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mahzen|Dagitim")
	int32 GrupYedekPayi = 1;

	/** Logda dağılımı yazdır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mahzen|Dagitim")
	bool bLogla = true;

	/** Dağıtımı elle tetikle (editörde test için). Normalde otomatik çalışır. */
	UFUNCTION(BlueprintCallable, Category = "Mahzen|Dagitim")
	void Dagit();

	/**
	 * Mühürleri ve anahtarları yeni rastgele tohumlarla baştan dağıtır ve yerleştirir.
	 * UMahzenHaritaAltSistemi, ızgara taramasında dağıtımın çözülemez çıktığını görürse
	 * çözülebilir bir dağıtım bulana kadar bunu tekrar çağırır.
	 */
	void YenidenDagit();

	/**
	 * Oyun SIRASINDA (ölen/çıkan oyuncunun eşyaları için): şu an kapısı kilitli ya da mühürlü
	 * OLMAYAN bölgelerden (serbest alan + kilidi açılmış, mühürlenmemiş odalar) rastgele bir
	 * anahtar noktası verir. 2. kat yalnız iki merdiven odası da açıksa dahil edilir.
	 * Kapı durumu `bp_kapı`dan (`gerekenanahtar`, `bKilidiAcildi`, `bMuhurlenmis`) okunur.
	 */
	static bool RastgeleAcikNokta(UWorld* Dunya, FVector& OutKonum);

	/** Aynı, ama `Dolu` listesindeki konumların 40 cm (XY) yakınındaki noktalar atlanır (üst üste anahtar olmasın). */
	static bool RastgeleAcikNokta(UWorld* Dunya, FVector& OutKonum, const TArray<FVector>& Dolu);

	/**
	 * 15.12: sarf eşyalarını oyuncu sayısına (N) göre üretip yerleştirir: çakmak 2N, çakmak gazı N+3, fener pili 5N, panzehir 3N.
	 * Eşyalar bm_key sınıfından doğar (alma/bırakma/envanter sistemi aynı kalsın) ve anahtarlarla AYNI yerleştirme yolundan geçer
	 * (çekmece/dolap içi, mobilya üstü). Çakmak ve gaz yalnız anahtarsız erişilebilir bölgelere gider (oyun bitirilebilsin).
	 * Yalnız sunucuda, oyun başına bir kez çağrılır.
	 */
	void SarfEsyalariDagit(int32 OyuncuSayisi);

	/** Adı sarf eşyasına uyan bm_key'in mesh/ölçek/malzemesini ayarlar (her makinede çağrılır). Sarf eşyası değilse false. */
	static bool SarfEsyaGorunumuUygula(AActor* Esya);

	/** Oda adlarının anahtar/mühür metinlerindeki karşılığı. 101..110 sırası. */
	static const TCHAR* OdaAnahtarParcasi(EMahzenOda Oda);

	/** "1. Kat ofis anahtarı" gibi bir addan (kat, oda) çıkarır. */
	static bool AdiCozumle(const FString& Ad, int32& OutKat, EMahzenOda& OutOda);

	/** Dağıtımda bu anahtarın/mührün (anahtarısmı) bırakıldığı dünya konumu; envanter "hangi odadan toplandı" için kullanır. */
	static bool EsyaKonumu(const FString& Ad, FVector& OutKonum);

	/** Anahtar hâlâ dağıtımda konduğu çekmecenin / dolap kapağının içindeyse o parçayı döner (yoksa nullptr). Parça kapalıyken alınamasın, açılınca alınabilsin diye. */
	static AActor* AnahtarKabi(const AActor* Anahtar);

protected:
	virtual void PostInitializeComponents() override;

private:
	/**
	 * 20 mührü (neckale) kasa yuvalarının arasında rastgele yer değiştirir (Fisher-Yates). Eski
	 * BP_MuhurKaristirici her makinede ayrı isim takası yapıyordu; burada konum takası yapılır ve
	 * AEsyaEsitleyici sunucudaki yerleşimi herkese yayar. Eski karıştırıcı etkisizleştirilir.
	 */
	void MuhurlariKaristir(FRandomStream& Rastgele);

	/**
	 * Bütün anahtarları (bm_key, KatmanNo > 0) kendi grubunun hedef noktalarına C++ ile koyar ve
	 * KatmanNo'yu 0 yapar; böylece bm_key'in kendi BeginPlay ışınlanması çalışmaz. Eski BP zemini
	 * uzun bir ışınla arıyordu: çoğu odada gerçek zemini bulamayıp anahtarı zeminin ALTINA (z≈101)
	 * ya da kat arasına (z≈394) düşürüyordu. Burada kısa (30 üstü / 60 altı) karmaşık ışın kullanılır.
	 */
	void AnahtarlariYerlestir(FRandomStream& Rastgele, bool bYalnizYeniler = false);
};
