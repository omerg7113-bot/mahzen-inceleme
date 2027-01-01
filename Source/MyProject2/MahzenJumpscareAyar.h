#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "MahzenJumpscareAyar.generated.h"

class UCurveVector;
class UCurveFloat;

/** Bir anahtar kare: saniye + kafa/çene değerleri. Zaman = kız kameraya vardıktan sonraki saniye (0 = vardığı an). */
USTRUCT(BlueprintType)
struct FJumpscareAnahtar
{
	GENERATED_BODY()

	/** Saniye (geliş bittikten sonra). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Sn = 0.0f;
	/** Yaw (derece): + yüz izleyicinin soluna döner, - sağına. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Yaw = 0.0f;
	/** Roll (derece): + saat yönü (sağ göz aşağıda). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Roll = 0.0f;
	/** Pitch (derece): + yüz aşağı bakar. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Pitch = 0.0f;
	/** Yan kayma (cm, + sağ) ve dikey kayma (cm, + yukarı). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Yan = 0.0f;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Dikey = 0.0f;
	/** Mesafe oranı: 0 = ayardaki mesafe, 0.2 = %20 uzak, -0.2 = %20 yakın. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Mesafe = 0.0f;
	/** Çene açıklığı 0-1. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Anahtar")
	float Cene = 0.95f;
};

/**
 * Yeni jumpscare sahnesi ayarları (29.11). Editörde: Edit > Project Settings > Game > "Mahzen Jumpscare";
 * kayıt Config/DefaultGame.ini [/Script/MyProject2.MahzenJumpscareAyar].
 * Kızın modeli, dokuları ve sesleri değişmez; yalnız kamera duruşu, baş/çene hareketi, zamanlama ve ekran efektleri.
 * Zincir: JumpscareBaslat -> (flaş stili) FlasYerelBaslat -> FlasGuncelle -> YeniSahneGuncelle -> JumpscareBitir/OlumEkraniGoster.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mahzen Jumpscare"))
class MYPROJECT2_API UMahzenJumpscareAyar : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UMahzenJumpscareAyar() { CategoryName = TEXT("Game"); SectionName = TEXT("Mahzen Jumpscare"); }

	/** Yeni sahne açık mı. Kapalıysa eski flaş zinciri (şimşek, boğma, devrilme) çalışır. */
	UPROPERTY(Config, EditAnywhere, Category = "Genel")
	bool bYeniSahne = true;

	// ---------------- SÜRE ----------------
	/** Sahneden önce tam sessizlik (sn). Bu sürede tüm ses kısılır. */
	UPROPERTY(Config, EditAnywhere, Category = "Sure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SessizlikSn = 0.15f;

	/** Yüzün hızla poz değiştirdiği ana sahne süresi (sn). */
	UPROPERTY(Config, EditAnywhere, Category = "Sure", meta = (ClampMin = "0.3", ClampMax = "8.0"))
	float SahneSn = 2.6f;

	/** Siyah ekranın kalma süresi (sn); sonra mevcut oyun akışı (ölüm ekranı / test döngüsü) devam eder. */
	UPROPERTY(Config, EditAnywhere, Category = "Sure", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float SiyahSn = 0.6f;

	// ---------------- KAMERA / KONUM ----------------
	/** Yüz genişliğinin ekran genişliğine oranı (0.85-1.0). Mesafe bundan ve kameranın görüş açısından hesaplanır. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.5", ClampMax = "1.2"))
	float YuzGenislikOrani = 1.02f;

	/** Kızın yüz genişliği (cm, dünya ölçüsü; hemşire modeli ~13). */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "5.0", ClampMax = "30.0"))
	float YuzGenislikCm = 13.0f;

	/** Gözlerin ekranın üstünden yüzdesi (0.32 = yukarıdan %32; üst üçte bir). Alın üstten kırpılır, çene alta taşar. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.1", ClampMax = "0.6"))
	float GozYuksekligiOrani = 0.32f;

	/** Pozdan pozda yüzün yatay kayma üst sınırı (ekran genişliği oranı; 0.12 = %12). */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	float YuzYanKaymaOrani = 0.12f;

	/** Kamera-yüz mesafesi (cm). 0 = otomatik: yüz genişliği YuzGenislikOrani'na uyacak mesafe hesaplanır; >0 = bu mesafe sabit kullanılır. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.0", ClampMax = "200.0"))
	float MesafeCm = 20.0f;

	/** Sahne sırasında kamera görüş açısı (FOV, derece); bitince eski değere dönülür. Geniş açı yüzü daha yakın/dramatik gösterir. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "30.0", ClampMax = "140.0"))
	float SahneFov = 90.0f;

	/** Pozdan pozda yüzün dikey kayma üst sınırı (ekran yüksekliği oranı; 0.08 = %8). */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	float YuzDikeyKaymaOrani = 0.08f;

	/** Yakın kırpma düzlemi (cm). Yüz çok yakın olduğu için düşük tutulur; jumpscare bitince 10 cm'ye döner. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.5", ClampMax = "10.0"))
	float YakinKirpmaCm = 1.5f;

	/** Kamera titremesi (derece, tepe). Asıl hareketi kafa yapar. Erişilebilirlik çarpanları (JsSarsintiCarpani, fotosensitivite) ayrıca uygulanır. */
	UPROPERTY(Config, EditAnywhere, Category = "Kamera", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float KameraTitremeDerece = 0.12f;

	// ---------------- SANİYE SANİYE ANAHTAR TABLOSU (en kolay elle ayar) ----------------
	/**
	 * Kafa hareketi anahtar tablosu: her satır bir saniyedeki poz. Satır ekle/sil/değiştir; kareler arası yumuşak geçiş.
	 * Boş değilse eğrilerden ve süpürme ayarlarından ÖNCE kullanılır. Sn = kız kameraya vardıktan sonraki saniye.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	TArray<FJumpscareAnahtar> KafaAnahtarlari;

	/** Açıkken kafa/boyun hareketi aşağıdaki ANİMASYON dosyasından okunur (bKafaSadece ile birlikte çalışır). Animasyon Content/Jumpscare/AS_Jumpscare_Kafa. */
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	bool bKafaAnimKullan = true;
	/** Kafa hareketi animasyonu (zaman = kız kameraya vardıktan sonraki saniye). */
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar", meta = (AllowedClasses = "/Script/Engine.AnimSequence"))
	FSoftObjectPath KafaAnimasyonu = FSoftObjectPath(TEXT("/Game/Jumpscare/AS_Jumpscare_Kafa.AS_Jumpscare_Kafa"));

	/** Fiziksel başlangıç: kız jumpscare başladığı an olduğu yerden (normal yürüyüş/duruş) kameraya yaklaşır; ışınlanma yok, duruşu yavaşça kameraya döner. */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis")
	bool bFizikselBaslangic = true;

	/** Gözlerde kırmızı iris diskleri: her karede kameraya bakar (göz kemiği yok; bu yüzden bileşenle). */
	UPROPERTY(Config, EditAnywhere, Category = "Goz")
	bool bIrisKirmizi = true;
	/** İki göz arası mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Goz", meta = (ClampMin = "3.0", ClampMax = "14.0"))
	float GozAraligiCm = 8.2f;
	/** Göz yuvarlağı yarıçapı (cm): iris bunun yüzeyinde kameraya doğru kayar. */
	UPROPERTY(Config, EditAnywhere, Category = "Goz", meta = (ClampMin = "0.3", ClampMax = "3.0"))
	float GozYaricapCm = 1.2f;
	/** İris yarıçapı (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Goz", meta = (ClampMin = "0.1", ClampMax = "2.0"))
	float IrisYaricapCm = 0.7f;

	/** Arka plan bulanıklığı (derinlik alanı): odak yüzde, uzak arka taraf bulanık. */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik")
	bool bArkaPlanBulanik = true;
	/** Diyafram f değeri: küçük = daha çok bulanık (1.0-2.8). */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "0.7", ClampMax = "16.0"))
	float ArkaPlanFStop = 1.2f;
	/** Sensör genişliği (mm): büyük = daha çok bulanık. */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "10.0", ClampMax = "300.0"))
	float ArkaPlanSensorMm = 100.0f;

	/** Açıkken YALNIZ kafa/boyun döner (gövde sabit). Kapalıyken eski davranış: tüm vücut döner. */
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	bool bKafaSadece = true;
	/** Kafa dönüş yönü işaretleri (+1 / -1): hareket ters dönerse ilgili sayıyı -1 yap. */
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	float KafaYawIsaret = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	float KafaPitchIsaret = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Anahtarlar")
	float KafaRollIsaret = 1.0f;

	/** Tablo değeri: anahtarlar arası Hermite (yumuşak) geçiş; ilk anahtardan önce/son anahtardan sonra sabit. */
	static FJumpscareAnahtar TabloDegeri(const TArray<FJumpscareAnahtar>& Dizi, float T)
	{
		FJumpscareAnahtar C;
		const int32 N = Dizi.Num();
		if (N == 0) { return C; }
		TArray<FJumpscareAnahtar> S = Dizi;
		S.Sort([](const FJumpscareAnahtar& A, const FJumpscareAnahtar& B) { return A.Sn < B.Sn; });
		if (T <= S[0].Sn) { return S[0]; }
		if (T >= S[N - 1].Sn) { return S[N - 1]; }
		int32 i = 0;
		while (i < N - 2 && T > S[i + 1].Sn) { ++i; }
		const FJumpscareAnahtar& P0 = S[i];
		const FJumpscareAnahtar& P1 = S[i + 1];
		const float D = FMath::Max(0.0001f, P1.Sn - P0.Sn);
		const float U = (T - P0.Sn) / D;
		const float U2 = U * U, U3 = U2 * U;
		const float H00 = 2 * U3 - 3 * U2 + 1, H10 = U3 - 2 * U2 + U, H01 = -2 * U3 + 3 * U2, H11 = U3 - U2;
		auto Egim = [&](int32 k, auto Al) -> float
		{
			if (k <= 0 || k >= N - 1) { return 0.0f; }
			return (Al(S[k + 1]) - Al(S[k - 1])) / FMath::Max(0.0001f, S[k + 1].Sn - S[k - 1].Sn);
		};
		auto Hermite = [&](auto Al) -> float
		{
			const float m0 = Egim(i, Al) * D, m1 = Egim(i + 1, Al) * D;
			return H00 * Al(P0) + H10 * m0 + H01 * Al(P1) + H11 * m1;
		};
		C.Sn = T;
		C.Yaw = Hermite([](const FJumpscareAnahtar& A) { return A.Yaw; });
		C.Roll = Hermite([](const FJumpscareAnahtar& A) { return A.Roll; });
		C.Pitch = Hermite([](const FJumpscareAnahtar& A) { return A.Pitch; });
		C.Yan = Hermite([](const FJumpscareAnahtar& A) { return A.Yan; });
		C.Dikey = Hermite([](const FJumpscareAnahtar& A) { return A.Dikey; });
		C.Mesafe = Hermite([](const FJumpscareAnahtar& A) { return A.Mesafe; });
		C.Cene = FMath::Clamp(Hermite([](const FJumpscareAnahtar& A) { return A.Cene; }), 0.0f, 1.0f);
		return C;
	}

	// ---------------- ELLE AYARLANAN EĞRİLER (Önizleme aktörü ile) ----------------
	/** Açıkken kafa hareketi ve çene aşağıdaki eğri asset'lerinden okunur (editörde "Jumpscare Onizleme" aktöründe görerek elle ayarlanır). Asset yoksa Supurme/Video ayarlarına düşer. */
	UPROPERTY(Config, EditAnywhere, Category = "Egriler")
	bool bEgrilerKullan = true;
	/** X = yaw (derece, + yüz izleyicinin soluna döner), Y = roll (derece, + saat yönü), Z = pitch (derece). Zaman = geliş bittikten sonraki saniye. */
	UPROPERTY(Config, EditAnywhere, Category = "Egriler", meta = (AllowedClasses = "/Script/Engine.CurveVector"))
	TSoftObjectPtr<UCurveVector> DonusEgrisi;
	/** X = yan kayma (cm, + sağ), Y = dikey (cm, + yukarı), Z = mesafe oranı (0.1 = %10 uzak). */
	UPROPERTY(Config, EditAnywhere, Category = "Egriler", meta = (AllowedClasses = "/Script/Engine.CurveVector"))
	TSoftObjectPtr<UCurveVector> KonumEgrisi;
	/** Çene açıklığı 0-1 (CeneKapanmaMin..CeneAcik arasına eşlenir). */
	UPROPERTY(Config, EditAnywhere, Category = "Egriler", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	TSoftObjectPtr<UCurveFloat> CeneEgrisi;

	// ---------------- TEK YAVAŞ SÜPÜRME (varsayılan hareket) ----------------
	/** Açıkken kafa YERİNDE SABİT durur ve yavaşça SAĞDAN SOLA doğru bir kez döner (SupurmeAciDerece toplam açı; başta sağa bakar, sonda sola), üstünde çok hafif titreme. Video izi ve rastgele pozlar devre dışı. */
	UPROPERTY(Config, EditAnywhere, Category = "Supurme")
	bool bTekSupurme = true;
	/** Süpürmenin süresi (sn; geliş bittikten sonra başlar) ve her iki yanda ekran genişliğinin kaçı kadar gideceği (0.25 = ±%25). */
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "0.3", ClampMax = "8.0"))
	float SupurmeSn = 2.3f;
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "0.0", ClampMax = "0.6"))
	float SupurmeYanOrani = 0.0f;
	/** Dönüşün toplam açısı (derece; 150 = sağa -75° bakıştan sola +75° bakışa), roll genliği ve çok hafif titreme (derece, Hz). */
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "0.0", ClampMax = "300.0"))
	float SupurmeAciDerece = 150.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float SupurmeRoll = 0.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float SupurmeTitremeDerece = 1.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Supurme", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float SupurmeTitremeHz = 9.0f;

	// ---------------- VİDEO KAFA HAREKETİ (Devour videosundan kare kare çıkarılan koreografi) ----------------
	/** Açıkken kafa, videodan kare kare ölçülen konum/dönüş/çene izini oynatır (sağa süpürme, sola profil, ortaya dönüş); döngüde her seferinde ayna çevrilir. Rastgele poz sistemi devre dışı kalır. */
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket")
	bool bVideoHareketi = false;
	/** Oynatma hızı (1 = videodaki hız, ~0.64 sn'lik iz). Küçük = daha yavaş. */
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float VideoHizCarpani = 0.6f;
	/** Yan/dikey kayma, dönme açıları ve yaklaşıp uzaklaşma çarpanları (1 = videodaki oran). */
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float VideoYanCarpani = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float VideoAciCarpani = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float VideoOlcekCarpani = 1.0f;
	/** Hareket bulanıklığı: kare başına kayma hızından türetilir; bu değer cm/sn cinsinden "tam bulanıklık" hızıdır. */
	UPROPERTY(Config, EditAnywhere, Category = "VideoHareket", meta = (ClampMin = "10.0", ClampMax = "1000.0"))
	float VideoBulanikHizi = 150.0f;

	// ---------------- VİDEO ÖLÇÜSÜ (Devour kısa videosundan çıkarıldı, 29.11) ----------------
	/** Açıkken mesafe ve kafa hareketi videodan ölçülen değerlerle çalışır (aşağıdaki Video* ayarları); YuzGenislikOrani ve rastgele pozlar devre dışı kalır. */
	UPROPERTY(Config, EditAnywhere, Category = "Video")
	bool bVideoOlcusu = false;
	/** Videoda gözler arası mesafe ekran YÜKSEKLİĞİNİN ~%21'i; kızın gözler arası gerçek mesafesi (cm). Mesafe: GozArasiCm / (oran * 2 * tan(dikey FOV / 2)). */
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "2.0", ClampMax = "15.0"))
	float GozArasiCm = 6.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.05", ClampMax = "0.8"))
	float GozArasiYukseklikOrani = 0.21f;
	/** Savrulma hızı (Hz; videoda ~8 karelik periyot = 3.6 Hz), yan salınım genliği (ekran yüksekliği oranı; videoda ~0.17). */
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.5", ClampMax = "12.0"))
	float VideoSalinimHz = 3.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "0.6"))
	float VideoYanYukseklikOrani = 0.17f;
	/** Dönme tepe açıları (derece): yaw (yüz yana döner, uçlarda profile yakın), roll ana + ikinci harmonik, pitch. */
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float VideoYaw = 50.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float VideoRoll = 22.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float VideoRoll2 = 12.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float VideoPitch = 8.0f;
	/** Salınımla birlikte mesafe değişimi (oran). */
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float VideoOneArkaOrani = 0.08f;
	/** Geliş başında kafa yana yatık (videoda ~-75°) ve alttan yükselir; varışa doğru 0'a iner. */
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	float GelisRoll = 0.0f;
	/** Arka plan siyah olsun: kızın etrafında içten siyah bir küre kurulur. Yarıçap = kızın o anki mesafesi + bu pay (cm): yakındaki duvar/lamba/meşale de gizlenir. */
	UPROPERTY(Config, EditAnywhere, Category = "Video")
	bool bKaranlikKure = true;
	UPROPERTY(Config, EditAnywhere, Category = "Video", meta = (ClampMin = "5.0", ClampMax = "300.0"))
	float KaranlikKureYaricapCm = 30.0f;

	// ---------------- GELİŞ (kızın kameraya atılışı) ----------------
	/** Sahnenin ilk bu kadar saniyesinde kız uzaktan kameraya doğru atılır; sonra yüz yüze sahne sürer (süre SahneSn içindedir). */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float GelisSn = 0.2f;
	/** Atılışın başladığı mesafe (cm, kameradan yüz merkezine). */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis", meta = (ClampMin = "20.0", ClampMax = "600.0"))
	float GelisMesafeCm = 150.0f;
	/** Hızlanma üssü (1 = sabit hız, 3 = önce yavaş sonra hızla çarpar). */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis", meta = (ClampMin = "1.0", ClampMax = "6.0"))
	float GelisEgrisi = 2.5f;
	/** Atılış sırasında kız uzaktayken görünsün diye yüz ışığının şiddet çarpanı (varışta 1'e iner) ve menzili otomatik genişler. */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis", meta = (ClampMin = "1.0", ClampMax = "20.0"))
	float GelisIsikCarpani = 6.0f;
	/** Sert çarpma sesi kızın kameraya vardığı anda mı (true) yoksa sahne başında mı (false) çalsın. */
	UPROPERTY(Config, EditAnywhere, Category = "Gelis")
	bool bVurusVarista = true;

	// ---------------- BAŞ SALLANMASI (Devour: sürekli savrulma, pozların üstüne biner) ----------------
	/** Kameraya vardıktan sonra kafa sürekli savrulur: yaw/roll/pitch tepe açıları (derece) ve hız (Hz). */
	UPROPERTY(Config, EditAnywhere, Category = "Sallanma", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float SallamaYaw = 20.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Sallanma", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float SallamaRoll = 14.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Sallanma", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float SallamaPitch = 8.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Sallanma", meta = (ClampMin = "0.5", ClampMax = "20.0"))
	float SallamaHz = 7.5f;

	// ---------------- BAŞ HAREKETİ ----------------
	/** Poz değişim aralığı alt/üst sınırı (sn). Her aralık bu iki değer arasından rastgele seçilir. */
	UPROPERTY(Config, EditAnywhere, Category = "Poz", meta = (ClampMin = "0.03", ClampMax = "1.0"))
	float PozAralikMinSn = 0.08f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz", meta = (ClampMin = "0.03", ClampMax = "1.0"))
	float PozAralikMaxSn = 0.15f;

	/** Poz seçim ağırlıkları (toplamın 1 olması gerekmez). Aynı poz art arda gelmez. */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float DuzAgirlik = 0.20f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float SolYatikAgirlik = 0.24f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float SagYatikAgirlik = 0.24f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float ProfilAgirlik = 0.20f;
	/** Kafanın yan yatıp 80-90 dereceye kadar döndüğü ara sıra gelen poz. */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float AsiriYatikAgirlik = 0.12f;

	/** Yatık pozlar: yana yatma açısı aralığı (derece). */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float YatikMinDerece = 35.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float YatikMaxDerece = 50.0f;
	/** Profil: yana dönme (yaw) aralığı (derece); saç yüzün bir kısmını kapatır. */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float ProfilMinDerece = 60.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float ProfilMaxDerece = 80.0f;
	/** Aşırı yatık: yana yatma aralığı (derece). */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float AsiriMinDerece = 80.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float AsiriMaxDerece = 90.0f;
	/** Düz poz: küçük sapma (derece). */
	UPROPERTY(Config, EditAnywhere, Category = "Poz")
	float DuzSapmaDerece = 4.0f;

	/** Her poz geçişinde kafanın kameraya yaklaşıp uzaklaşma payı (mesafe oranı; 0.05-0.10). */
	UPROPERTY(Config, EditAnywhere, Category = "Poz", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float OneArkaMinOran = 0.05f;
	UPROPERTY(Config, EditAnywhere, Category = "Poz", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float OneArkaMaxOran = 0.10f;

	// ---------------- HAREKET BULANIKLIĞI ----------------
	/** Poz geçişinde kısa hareket bulanıklığı (0 = kapalı, 1 = tam). */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HareketBulanikligi = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float BulanikSuresiSn = 0.10f;
	/** Motion blur üst sınırı (ekran yüzdesi). */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float BulanikMaks = 60.0f;

	// ---------------- AĞIZ / ÇENE ----------------
	/** Çene açıklığı (JawOpen morph, 0-1). Ağız neredeyse hep bu değerde. */
	UPROPERTY(Config, EditAnywhere, Category = "Agiz", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float CeneAcik = 1.0f;
	/** Ağzın arada biraz kapandığı en düşük açıklık: ASLA 0'a inmez. */
	UPROPERTY(Config, EditAnywhere, Category = "Agiz", meta = (ClampMin = "0.2", ClampMax = "1.0"))
	float CeneKapanmaMin = 0.70f;
	/** Saniyede kaç kez biraz kapanıp tekrar açılsın. */
	UPROPERTY(Config, EditAnywhere, Category = "Agiz", meta = (ClampMin = "0.0", ClampMax = "8.0"))
	float CeneKapanmaHz = 2.5f;
	/** Çenenin çok hafif titremesi: genlik (morph birimi) ve hız (Hz). */
	UPROPERTY(Config, EditAnywhere, Category = "Agiz", meta = (ClampMin = "0.0", ClampMax = "0.2"))
	float CeneTitremeGenlik = 0.03f;
	UPROPERTY(Config, EditAnywhere, Category = "Agiz", meta = (ClampMin = "1.0", ClampMax = "40.0"))
	float CeneTitremeHz = 16.0f;

	// ---------------- EKRAN EFEKTİ ----------------
	/** Kenar vinyeti (0-1) ve renk kayması (chromatic aberration, 0-5). */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Vinyet = 0.90f;
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float RenkKaymasi = 1.5f;
	/** Yüz ışığı (cd) ve kameraya göre konumu (cm: ileri, yukarı). Yüz kameraya 5-10 cm yakınken ışık YÜZÜN ARKASINDA kalmasın diye kameranın hizasında/gerisinde durur. Konsol: mahzen.JsYuzIsikSiddeti / JsYuzIsikOn / JsYuzIsikYukari (-999 = ayarı kullan). */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "0.0", ClampMax = "200.0"))
	float YuzIsikSiddeti = 4.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "-30.0", ClampMax = "30.0"))
	float YuzIsikOnCm = -2.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "-30.0", ClampMax = "30.0"))
	float YuzIsikYukariCm = 4.0f;
	/** YÜZ IŞIĞI artık kameraya bağlı yönlü ışıktır (mesafe/konum sorunu yok): şiddet lux (YuzIsikSiddeti), yukarıdan eğim (derece; negatif = yukarıdan aşağı), kendi gölgesi (göz çukurları/ağız içi koyu kalır). Yalnız ışık kanalı 1 (kız); koridor ışıkları yüze vurmaz. */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "-80.0", ClampMax = "80.0"))
	float YuzIsikEgim = -22.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Efekt")
	bool bYuzIsikGolge = true;
	/** Yüz ışığının rengi: soluk gri-beyaz (turuncu koridor ışığı yüze vurmaz; kız yalnız bu ışık kanalında aydınlanır). */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt")
	FLinearColor YuzIsikRengi = FLinearColor(0.80f, 0.84f, 0.88f, 1.0f);
	/** Hareket bulanıklığı hedef FPS (düşük = uzun pozlama = belirgin bulanıklık). */
	UPROPERTY(Config, EditAnywhere, Category = "Bulaniklik", meta = (ClampMin = "1", ClampMax = "120"))
	int32 BulanikHedefFps = 12;
	/** Kameraya yapışma anından önce ekran donuk kalsın (oyun zamanı sessizlik süresince durur). */
	UPROPERTY(Config, EditAnywhere, Category = "Sure")
	bool bEkranDonuk = true;
	/** Sahne sırasında ekrandaki hata ayıklama yazıları (sarı PrintString yazıları) gizlensin. */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt")
	bool bHataAyiklamaYazilariniKapat = true;
	/** Beyaz parlak göz küreleri (eski görünüm) açık mı; kapalıysa kızın kendi koyu gözleri görünür. */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt")
	bool bBeyazGozler = false;
	/** Yüz ışığının mevcut şiddetine çarpan (arka plan siyah, yalnız yüz aydınlanır). */
	UPROPERTY(Config, EditAnywhere, Category = "Efekt", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float YuzIsikCarpani = 1.0f;

	// ---------------- ERİŞİLEBİLİRLİK ----------------
	/** Fotosensitivite açıkken poz aralığı bu çarpanla uzar (daha seyrek) ve dönme açıları bu çarpanla küçülür. */
	UPROPERTY(Config, EditAnywhere, Category = "Erisilebilirlik", meta = (ClampMin = "1.0", ClampMax = "6.0"))
	float FotoAralikCarpani = 2.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Erisilebilirlik", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FotoAciCarpani = 0.5f;

	// ---------------- SES (mevcut sesler; seviyeler JsSesSeviyesi ile çarpılır) ----------------
	/** Sahneden önceki sessizlikte tüm sesi kıs, siyaha kesilince de sesi bir anda kes (siyah süresince sessiz). */
	UPROPERTY(Config, EditAnywhere, Category = "Ses")
	bool bSessizlikteSesiKis = true;
	UPROPERTY(Config, EditAnywhere, Category = "Ses", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float VurusSeviye = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Ses", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float CiglikSeviye = 0.9f;
	UPROPERTY(Config, EditAnywhere, Category = "Ses", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BasSeviye = 0.9f;
	UPROPERTY(Config, EditAnywhere, Category = "Ses", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float TizSeviye = 0.55f;

	static const UMahzenJumpscareAyar* Al() { return GetDefault<UMahzenJumpscareAyar>(); }
};
