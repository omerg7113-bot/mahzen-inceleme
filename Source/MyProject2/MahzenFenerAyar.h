#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MahzenFenerAyar.generated.h"

/** Fenerin bulunduğu mekân türü (mekân profili seçer). */
UENUM(BlueprintType)
enum class EFenerMekan : uint8
{
	Koridor  UMETA(DisplayName = "Dar koridor"),
	Oda      UMETA(DisplayName = "Normal oda"),
	Salon    UMETA(DisplayName = "Buyuk salon"),
	Merdiven UMETA(DisplayName = "Merdiven"),
};

/** Bir mekân profilinin ışık değerleri (şiddet cd, koniler derece, menzil cm). */
struct FFenerProfilDeger
{
	float Siddet = 4200.f;
	float IcKoni = 20.f;
	float DisKoni = 50.f;
	float Menzil = 1500.f;
};

/**
 * El feneri ana ayarları. Editörde: Edit > Project Settings > Game > "Mahzen Fener".
 * Blueprint (BP_FirstPersonCharacter) editörde açılırken çöktüğü için ayarlar buraya taşındı.
 * Değerler oyun başlayınca fener ışığına ve FenerPili'ye uygulanır; kaydı Config/DefaultGame.ini'ye yazılır.
 * Konsol komutları (mahzen.FenerCarpan / FenerUs / FenerMin) varsa bunların ÜSTÜNE geçer (hızlı deneme için).
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mahzen Fener"))
class MYPROJECT2_API UMahzenFenerAyar : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UMahzenFenerAyar() { CategoryName = TEXT("Game"); SectionName = TEXT("Mahzen Fener"); }

	/** Fenerin ham parlaklığı. Yerler karanlıksa artır. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0"))
	float Siddet = 4000.f;

	/** true: halkalı IES profili kullanılır (halka halka ışık). false: IES kaldırılır, tek yumuşak ışık diski olur. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik")
	bool bIesProfili = false;

	/** IES kapalıyken Siddet bu kata çarpılır (IES merkezde ~30 kat güçlüdür; tek diskte patlama olmasın diye daha düşüktür). Karanlıksa artır, parlaksa azalt. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "1.0", ClampMax = "60.0"))
	float DuzIsikKazanci = 1.f;

	/** Fener rengi (Kelvin). 5200 = sıcak/sarımsı, 6500 = nötr beyaz, 8000 = hafif soğuk beyaz. 0 = Blueprint'teki değer. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0", ClampMax = "12000.0"))
	float Sicaklik = 5000.f;

	/** Fenerin parlak vuruş (specular) çarpanı. 1 = ıslak/parlak duvar, 0 = tamamen mat. Gerçek el feneri için 0.2-0.4. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float YansimaOlcegi = 0.55f;

	/** Işık süzmesi (huzme): fener ışığının sise verdiği ışık. 0 = süzme yok, 1-3 = görünür huzme. Hacimsel sisi olan sahnede çalışır. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float SisIsigi = 0.2f;

	/** Ek parlaklık çarpanı (1 = değişiklik yok, 2 = iki kat). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0"))
	float ParlaklikCarpani = 1.f;

	/** Işığın ulaştığı mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "100.0"))
	float Menzil = 1500.f;

	/** Koninin tam parlak iç açısı (derece). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float IcKoni = 22.f;

	/** Koninin dış açısı (derece). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float DisKoni = 50.f;

	/** Yakın yüzeyde kısmanın alt sınırı. 1 = kısma yok (yakın duvarlar patlayabilir), küçük = yakında çok kısılır (karanlık). */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinSiddetOrani = 0.15f;

	/** Kısma üssü. 0 = kısma yok, 1 = yumuşak, 2 = her mesafede aynı aydınlık. */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float KismaUssu = 0.f;

	/** Kısmanın başladığı mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "30.0"))
	float ReferansMesafe = 160.f;

	/** Uzak yüzeyde şiddetin en fazla kaç kat artabileceği (uzağı net göstermek için). 1 = uzakta güçlenme yok. */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float MaxGuclenme = 1.f;

	/** Kısma geçiş hızı. Büyük = anında (gecikme yok), küçük = yumuşak/yavaş. 40 = pratikte anında. */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float YumusatmaHizi = 40.f;

	/** Mesafe ölçümünün ulaştığı en uzak nokta (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Yakin Yuzey", meta = (ClampMin = "300.0"))
	float OlcumMesafesi = 4000.f;

	/** Dolgu ışığı şiddeti = ana fener şiddeti x bu oran. Ana fener dar IES profili yüzünden çok yoğun, bu yüzden dolgu için yüksek değer gerekir (3 = çekirdeğin kabaca %10'u). 0 = dolgu yok. */
	UPROPERTY(Config, EditAnywhere, Category = "Dolgu Isigi", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float DolguOrani = 0.10f;
	/** Dolgunun düz bakarkenki oranı (1 = her zaman tam, yere bakınca ek artış yok). */
	UPROPERTY(Config, EditAnywhere, Category = "Dolgu Isigi", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DolguTabani = 1.0f;

	/** Dolgunun tam aydınlık verdiği iç açı (derece). 2. halkaya kadar ışık için 25 civarı. */
	UPROPERTY(Config, EditAnywhere, Category = "Dolgu Isigi", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float DolguIcKoni = 30.f;

	/** Dolgunun dış açısı (derece): ışığın tamamen söndüğü açı. */
	UPROPERTY(Config, EditAnywhere, Category = "Dolgu Isigi", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float DolguDisKoni = 80.f;

	/** Dolgunun ulaştığı mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Dolgu Isigi", meta = (ClampMin = "100.0"))
	float DolguMenzil = 1500.f;

	// ---- Işık takımı: yüzdeler "ana fenerin tepe şiddetinin %'si" (IES kazancı hesaba katılır) ----

	/** Ana spotun dikey eğimi (derece, negatif = aşağı). Zemini biraz daha aydınlatır. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "-15.0", ClampMax = "5.0"))
	float AnaPitch = -7.f;

	/** Ana spotun kaynak yarıçapı (cm). Küçük = keskin ama doğal kontak gölgesi. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float KaynakYaricap = 3.f;

	/** Fener isik yonu merkezleme orani: 0 = kameraya paralel (+AnaPitch), 1 = tam merkezleme (hedef noktaya). 250 cm'den uzak hedeflerde hep 1; yakinda bu degere yumusak gecer. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MerkezlemeOrani = 0.5f;

	/** Fener konumu, kamera-yerel (cm): ileri / sag / yukari. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik")
	float FenerOfsetIleri = 47.f;

	UPROPERTY(Config, EditAnywhere, Category = "Isik")
	float FenerOfsetSag = 22.f;

	UPROPERTY(Config, EditAnywhere, Category = "Isik")
	float FenerOfsetYukari = -18.f;

	/** Kamera altı minik dolgu (gölgesiz nokta): ana tepe şiddetinin yüzdesi. Yakın zemin içindir. 0 = kapalı. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float AltDolguYuzde = 3.f;

	/** Alt dolgunun ulaştığı mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "50.0"))
	float AltDolguMenzil = 400.f;

	/** Ortam tabanı: fener kapalıyken bile siluetleri seçtiren, çok zayıf, soğuk, gölgesiz ışık. Ana tepe şiddetinin YÜZDESİ. 0 = kapalı. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float OrtamYuzde = 0.f;

	/** Ortam ışığı menzili (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "200.0"))
	float OrtamMenzil = 1200.f;

	/** Ortam ışığı rengi (soğuk mavi-gri). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi")
	FLinearColor OrtamRenk = FLinearColor(0.55f, 0.65f, 0.9f, 1.f);

	/** Sahte sekme: ışığın çarptığı noktada zayıf, gölgesiz dolgu (GI kapalı olduğu için). Ana tepe şiddetinin yüzdesi. 0 = kapalı. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float SekmeYuzde = 0.f;

	/** Sekme ışığının menzili (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "50.0"))
	float SekmeMenzil = 350.f;

	/** Sekme ışığının rengi (duvar/zemin rengine yakın, soluk sıcak). */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi")
	FLinearColor SekmeRenk = FLinearColor(1.f, 0.82f, 0.62f, 1.f);

	/** Karakterin hep açık nokta ışığı (etrafı aydınlatan) şiddet çarpanı. 0 = kapalı: ışık yalnız fener konisinde. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float NoktaIsigiCarpani = 0.f;

	/** true: kol/fener meshi fener ışığıyla aydınlanır (sağ alt köşede parlak leke yapabilir). false: ışık kanalı 1'e taşınır, ışık almaz. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi")
	bool bElMeshiAydinlansin = false;

	/** Fener meshinin lens camı (M_Glass_Flashlight) saf emissive: ekranın sağ altında sürekli parlak nokta yapıyordu. Bu değer o malzemenin "Value" çarpanıdır (yalnız yerel oyuncunun kendi ekranında). 0 = lens parlamaz. */
	UPROPERTY(Config, EditAnywhere, Category = "Isik Takimi", meta = (ClampMin = "0.0", ClampMax = "50.0"))
	float LensParlaklik = 0.1f;

	/** Uzaktaki oyuncuların fenerinin gölge çözünürlük ölçeği ve görüş mesafesi sınırı (co-op maliyeti). */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float UzakGolgeOlcegi = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = "500.0"))
	float UzakMaksMesafe = 3500.f;

	// ---- Mekân profilleri: fener bulunduğu yere göre yumuşakça değişir ----

	/** true: şiddet/koni/menzil mekân profilinden gelir (üstteki Siddet/IcKoni/DisKoni/Menzil yalnız false iken kullanılır). */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri")
	bool bMekanProfilleri = true;

	/** Profil şiddetlerine ortak çarpan. Aşağıdaki cd değerleri harfiyen alınır (1 = birebir); bu sahnenin pozlaması daha karanlık olduğu için varsayılan yüksek. */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri", meta = (ClampMin = "0.0", ClampMax = "50.0"))
	float ProfilSiddetOlcegi = 8.f;

	/** Profiller arası geçiş süresi (sn). */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float ProfilGecisSuresi = 0.7f;

	/** Bölge ızgara alanı (m²) bu değerden büyükse "büyük salon" sayılır (adında koridor/merdiven geçmeyen bölgeler için). */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri", meta = (ClampMin = "5.0"))
	float BuyukSalonAlani = 45.f;

	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Koridor", meta = (ClampMin = "0.0"))
	float KoridorSiddet = 3200.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Koridor", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float KoridorIcKoni = 22.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Koridor", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float KoridorDisKoni = 52.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Koridor", meta = (ClampMin = "100.0"))
	float KoridorMenzil = 1200.f;

	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Oda", meta = (ClampMin = "0.0"))
	float OdaSiddet = 4200.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Oda", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float OdaIcKoni = 20.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Oda", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float OdaDisKoni = 50.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Oda", meta = (ClampMin = "100.0"))
	float OdaMenzil = 1500.f;

	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Salon", meta = (ClampMin = "0.0"))
	float SalonSiddet = 5000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Salon", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float SalonIcKoni = 16.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Salon", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float SalonDisKoni = 42.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Salon", meta = (ClampMin = "100.0"))
	float SalonMenzil = 2000.f;

	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Merdiven", meta = (ClampMin = "0.0"))
	float MerdivenSiddet = 4000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Merdiven", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float MerdivenIcKoni = 20.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Merdiven", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float MerdivenDisKoni = 48.f;
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Merdiven", meta = (ClampMin = "100.0"))
	float MerdivenMenzil = 1400.f;

	/** Pil bu orantının (0..1) altına düşünce fener zayıflar. */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Pil", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float PilDusukEsik = 0.20f;

	/** Düşük pilde şiddet çarpanı. */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Pil", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float PilDusukSiddet = 0.65f;

	/** Düşük pilde koni çarpanı (0.90 = %10 daha dar). */
	UPROPERTY(Config, EditAnywhere, Category = "Mekan Profilleri|Pil", meta = (ClampMin = "0.3", ClampMax = "1.0"))
	float PilDusukKoni = 0.90f;

	FFenerProfilDeger ProfilDegeri(EFenerMekan Mekan) const
	{
		FFenerProfilDeger D;
		switch (Mekan)
		{
		case EFenerMekan::Koridor:  D.Siddet = KoridorSiddet;  D.IcKoni = KoridorIcKoni;  D.DisKoni = KoridorDisKoni;  D.Menzil = KoridorMenzil;  break;
		case EFenerMekan::Salon:    D.Siddet = SalonSiddet;    D.IcKoni = SalonIcKoni;    D.DisKoni = SalonDisKoni;    D.Menzil = SalonMenzil;    break;
		case EFenerMekan::Merdiven: D.Siddet = MerdivenSiddet; D.IcKoni = MerdivenIcKoni; D.DisKoni = MerdivenDisKoni; D.Menzil = MerdivenMenzil; break;
		default:                    D.Siddet = OdaSiddet;      D.IcKoni = OdaIcKoni;      D.DisKoni = OdaDisKoni;      D.Menzil = OdaMenzil;      break;
		}
		return D;
	}

	// ---- Görünüm (kamera post-process): referans görüntülerdeki gri-bej, yüksek kontrast, bloomsuz hava ----

	/** true: aşağıdaki görünüm değerleri yerel oyuncunun kamerasına yazılır (başka sistemin sahiplendiği alanlara dokunulmaz). */
	UPROPERTY(Config, EditAnywhere, Category = "Gorunum")
	bool bGorunumPP = true;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "8.0"))
	float GorBloom = 0.25f;

	/** Bloom eşiği: yüksek = yalnız çok parlak yerler parlar. */
	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "-1.0", ClampMax = "10.0"))
	float GorBloomEsik = 1.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GorVinyet = 0.4f;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float GorDoygunluk = 0.85f;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float GorKontrast = 1.1f;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GorGrain = 0.12f;

	UPROPERTY(Config, EditAnywhere, Category = "Gorunum", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float GorKromatik = 0.15f;
};




