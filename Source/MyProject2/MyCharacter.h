// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "MyCharacter.generated.h"

class UAnimSequenceBase;
class UCameraComponent;
class UPointLightComponent;
class UCameraShakeBase;
class USkeletalMesh;
class USkeletalMeshComponent;
class USoundBase;

UENUM(BlueprintType)
enum class Ekaraktermodlari : uint8
{
	NewEnumerator0 UMETA(DisplayName = "Agresif Mod"),
	NewEnumerator1 UMETA(DisplayName = "Takipçi Mod"),
	NewEnumerator2 UMETA(DisplayName = "Hayalet Mod")
};

class APlayerController;

/** Bir jumpscare "tipi": ses + zamanlama ayarı. JsVaryantlar boşsa mevcut davranış aynen çalışır. Replike DEĞİL (yerel sunum). */
USTRUCT(BlueprintType)
struct FJsVaryantAyari
{
	GENERATED_BODY()

	/** Beklenti süresi (FlasOnSure) çarpanı. 1 = değişmez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float OnSureCarpani = 1.0f;

	/** Eski sürüşte (bFlasStili kapalı) jumpscare süresi (EfSure) çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float EfSureCarpani = 1.0f;

	/** Doluysa varsayılan beklenti (yükselen gerilim) sesi yerine çalar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USoundBase> BeklentiSesi = nullptr;

	/** Doluysa varsayılan vuruş (JsHitSesi) yerine çalar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USoundBase> VurusSesi = nullptr;
};

/**
 * Hayalet geçişi durumu (REPLIKE, RepNotify): hedef mod + geçişin başladığı sunucu saati + geçiş başındaki görünürlük.
 * Fade eğrisi bundan HER makinede yerel hesaplanır (kare başına trafik yok; geç katılan oyuncu son durumu hemen görür).
 */
USTRUCT()
struct FHayaletGecis
{
	GENERATED_BODY()

	UPROPERTY()
	bool bHayalet = false;

	/** Geçişin başladığı sunucu dünya saniyesi (GetServerWorldTimeSeconds). Çok eski = fade bitmiş. */
	UPROPERTY()
	float BaslangicZamani = -1000.0f;

	/** Geçiş başlarken kızın görünürlüğü (yarıda yön değişince sıçrama olmasın). */
	UPROPERTY()
	float BaslangicGorunurluk = 1.0f;

	/** Geçiş süresi (sn): sunucu başlatırken yazar; tüm makineler aynı süreyle hesaplar. */
	UPROPERTY()
	float Sure = 3.0f;
};

UCLASS()
class MYPROJECT2_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

protected:
	virtual void BeginPlay() override;

	UPROPERTY()
	UUserWidget* AktifWidget = nullptr;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// --- DEĞİŞKENLER ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variables")
	int32 kalansure;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variables")
	Ekaraktermodlari guncelmod;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variables")
	Ekaraktermodlari BeklenenMod;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variables")
	FString GelecekModAdi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variables")
	int32 zorlukdereceleri;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> KizYurume;

	// --- OYUN SONU ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameOver")
	float OlumMesafesi = 170.0f;

	// Yere düştükten sonra ekranın yavaşça kararma süresi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameOver")
	float KararmaSuresiToplam = 2.5f;

	// Boşsa native "THE END / YOU DIED" ekranı çizilir; doluysa bu widget kullanılır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameOver")
	TSubclassOf<UUserWidget> OlumEkraniWidget;

	// --- JUMPSCARE ---

	// Kameraya yapışacak yüzün kameradan uzaklığı (birim). PIE'de 130 doğrulandı;
	// 45 gibi değerlerde ekranı saç kaplıyor çünkü karakter ~3.5 m boyunda.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float YuzMesafesi = 130.0f;

	// Yüzün dikey kaydırması; 0 = tam kamera hizası.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float YuzYukseklikOfseti = 0.0f;

	// Mesh'in kameraya dönük olmasını sağlayan yaw. PIE'de 0 doğrulandı (180 sırtını dönüyor).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float YuzYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float YuzPitch = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float OlcekCarpani = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	FName KafaKemigiAdi = TEXT("head");

	// korkunoktası altındaki mesh bileşeninin adı (Arrow'a bağlı olan otomatik bulunur).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	FName KorkuMeshAdi = TEXT("SkeletalMesh");

	// --- Jumpscare gözleri -------------------------------------------------
	// Kızın yüzü saç perdesinin altında ve dokudaki gözleri koyu lekeler; jumpscare anında
	// mesh'in altına iki küre göz + gözbebeği eklenir. Konumlar mesh uzayında (birim = uu,
	// ölçek 1'de): x yan, y yüz yönü, z yükseklik. Ölçüm: Blender ışın izi, göz hizası z≈3.655,
	// göz bölgesi yüz yüzeyi y≈-0.205 (Blender) → UE'de y=+20.5.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	bool bGozlerEkle = true;

	// Gözün yarıçapı (uu). 2.2 = iri, hafif fırlamış göz.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozYaricap = 2.5f;

	// Gözbebeğinin yarıçapı; küçük = süt gibi bakışlı, rahatsız edici.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozbebegiYaricap = 0.65f;

	// İki gözün merkezi arası yarı mesafe.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozYanOfset = 3.3f;

	// Göz merkezinin yüz yönündeki konumu (yüz yüzeyi ≈20.5).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozOnOfset = 21.0f;

	// Göz merkezinin mesh uzayındaki yüksekliği.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozYukseklik = 365.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	FLinearColor GozRengi = FLinearColor(0.88f, 0.78f, 0.64f, 1.0f);

	// Gözlerin "patlayarak" açıldığı an (jumpscare saniyesi): tek karede 0'dan iri boyuta, sonra oturur.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozAcilmaAni = 0.18f;

	// Göz kapağı: vuruştan önce üst kapak bu oranda kapalı (0 açık, 1 kapalı); vuruşta tek karede 0'a açılır. Kırpma yok.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozKapakOnce = 0.55f;

	// Kapağın deri rengi (M_Goz'un SkinColor parametresi).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	FLinearColor GozKapakRengi = FLinearColor(0.16f, 0.09f, 0.075f, 1.0f);

	// Vuruşta kafanın öne atılması (uu, ~0.12 sn'de söner). Yakın kırpma yüzünden mesafe 40'ın altına inmez.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float BoyunUzama = 4.0f;

	// DOF odağı = yüz mesafesi − bu değer (gözler kafa kemiğinin ~26 uu önünde; 28 = gözlerde net).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozOdakOfseti = 28.0f;

	// Jumpscare boyunca kamera FOV'u (derece). Dar FOV yakın yüzdeki perspektif uzamasını (burun/çene) azaltır.
	// 0 = oyuncunun kendi FOV'u. Vuruşta FovVurus kadar artar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float JumpscareFov = 65.0f;

	// Kız önce NORMAL görünür: bu süre boyunca (sn) sakin yüz, kapalı ağız, titreme yok. Sonra dönüşüm başlar.
	// (A varyantı; B varyantı bunun %30'unu kullanır.) Kamera yaklaşması BP'deki yapisma_suresi/cekme_gecikmesi ile bu sürenin etrafında ayarlanır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float NormalSure = 1.0f;

	// Jumpscare süresince ekrana yapışan kan sıçraması post-process'i (çerçeve gibi görünüyordu) — kapalı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	bool bKanSicrama = false;

	// M_Goz2 parametreleri.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	FLinearColor GozSklera = FLinearColor(0.78f, 0.74f, 0.66f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	FLinearColor GozIrisRengi = FLinearColor(0.16f, 0.12f, 0.09f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozIrisOrani = 0.34f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozbebegiOrani = 0.14f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Goz")
	float GozDamarMiktari = 1.0f;

	// Yüz derisi materyalinin `Parlaklik` çarpanı (yüz siyah kalmasın).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yuz")
	float YuzParlaklik = 1.8f;

	// Ana ışığın (KanIsigi, alttan) yana kayması ve göz bölgesi dolgu ışığı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float KanIsikYan = 30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	FLinearColor GozIsikRengi = FLinearColor(1.0f, 0.85f, 0.70f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float GozIsikSiddeti = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float GozIsikYaricap = 80.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float GozIsikOn = 30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float GozIsikDikey = 12.0f;

	// --- Jumpscare ritmi ve ekran efektleri -------------------------------------
	// Yüzün titremesi ve ağız hareketi bu kare hızına kilitlenir (stop-motion hissi; 0 = pürüzsüz).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float KorkuFps = 14.0f;

	// Vuruş anında FOV'a eklenen ani artış (derece), 0.25 sn'de söner.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float FovVurus = 12.0f;

	// Jumpscare boyunca kenarlarda kromatik sapma ve koyu vinyet.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float JumpscareFringe = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float JumpscareVinyet = 0.85f;

	// Yüz belirmeden önce fenerin titrediği beklenti süresi (sn). 0 = yok.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Ritim")
	float JumpscareOnSure = 0.5f;

	// Jumpscare'in ilk anında gösterilen AĞZI KAPALI mesh (yüzünde delik ve diş yok).
	// Doluysa kız önce bununla belirir, çekme anında KorkuMeshVarligi'na geçilir.
	// Yüzde kalıcı bir ağız deliği olduğu için "kapalı ağız" tek mesh'le mümkün değil.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	TObjectPtr<USkeletalMesh> KorkuMeshKapali = nullptr;

	// Kaç saniye sonra ağzı açık mesh'e geçilsin (çekme anıyla aynı tutulmalı).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float MeshDegisimAni = 0.45f;

	// Doluysa jumpscare anında rig'deki mesh bununla değiştirilir.
	// Mevcut Tripo modelinde modellenmiş bir yüz yok; düzgün yüzlü bir karakter
	// bulunduğunda buraya atamak yeterli, kod değişmesi gerekmez.
	// Yeni mesh'in kafa kemiği farklı adlanıyorsa KafaKemigiAdi'ni de güncelle.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	TObjectPtr<USkeletalMesh> KorkuMeshVarligi = nullptr;

	// Jumpscare başladıktan kaç saniye sonra karakter yere düşmeye başlasın.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float JumpscareSuresi = 1.5f;

	// BOĞMA: jumpscare süresinin son BogmaSuresi saniyesinde kız bizi kollarıyla boğar
	// (yüz daha da yaklaşır, kamera çenemiz kalkmış gibi yukarı bakar, güçlü çırpınma).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	float BogmaSuresi = 1.3f;

	// Boğulurken kameranın yukarı bakış açısı (derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	float BogmaPitch = 16.0f;

	// Boğulurken yüzün kameraya yaklaştığı mesafe.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	float BogmaMesafe = 70.0f;

	// Boğulurken çırpınma (kamera roll/yaw) genliği, derece.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	float BogmaCirpinma = 7.0f;

	// ===== FENER FLAŞI TARZI JUMPSCARE =====
	// Açıksa yakalanma: 1 sn beklenti (gerilim sesi yükselir, fener titrer) → 2 flaş: [1] BÜYÜK ŞİMŞEK, kız uzakta belirir
	// (gök gürültüsü) → zifiri karanlık → [2] kız yüzü kameraya TAM YAPIŞIR + çığlık → siyaha kes → YOU DIED.
	// (Eskiden 3 flaştı; ortadaki kaldırıldı. FlasSure2/FlasMesafe2 artık kullanılmaz, uyumluluk için duruyor.)
	// Kapalıysa eski sürüş (boğma) çalışır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	bool bFlasStili = true;

	// Yakalanınca jumpscare bu kadar saniye GECİKEBİLİR (oyuncu serbest). 0 = anında (varsayılan; test döngüsündeki
	// bekleme ayrıca mahzen.JumpscareDonguAra ile ayarlanır). Yalnız sunucuda sayılır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gecikme", meta = (ClampMin = "0"))
	float JumpscareGecikmeSn = 0.0f;

	/** Yakalanma ile jumpscare arasındaki gecikmeye eklenen rastgele sapma (± sn). 0 = sapma yok (bugünkü davranış).
	 *  Yalnız JumpscareGecikmeSn > 0 ise etkilidir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gecikme", meta = (ClampMin = "0"))
	float JumpscareGecikmeSapma = 0.0f;

	// Açıksa son flaştan sonra siyaha KESMEK yerine: yüz kameraya yapışık kalıp sarsılır (boğma) → kamera yere devrilir
	// (DusmeyeBasla) → karartma → YOU DIED. Kapalıysa eski kısa bitiş.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	bool bFlasUzunBitis = true;

	// Boğma evresinin süresi (sn): yüz kameraya yapışık, sarsıntı artar, kamera yukarı kalkar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0"))
	float FlasBogmaSure = 1.8f;

	// Boğma evresinde şimşek ışığı çarpanı (flaş anına göre; titremesiz). Yüzün asıl aydınlığı FlasYuzIsikSiddeti'nden gelir.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0", ClampMax = "1"))
	float FlasBogmaIsik = 0.25f;

	// SIRA: yakalanınca önce HALÜSİNASYON (sahte kız kısaca belirir), sonra şimşekli gösterim, sonra jumpscare.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sira")
	bool bHalusinasyonOnce = true;

	// Halüsinasyonun görünüp kaybolması için beklenen süre (sn); sonra beklenti ve şimşek başlar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sira", meta = (ClampMin = "0"))
	float HalusinasyonOnSure = 1.7f;

	// Eskiden beklenti evresinde fener 0.07 sn'de bir aç/kapa titriyordu (strobe). Kapalı: fener sabit kalır.
	// Fener titremesi artık OYUNDA kız çok yakınken olur (UFenerPili: Kiz Titreme).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sira")
	bool bFlasOnFenerTitre = false;

	// Son flaşta ve boğmada yüzü aydınlatan yumuşak, GÖLGESİZ dolgu ışığı (cd) ve yarıçapı; yüz karanlık kalmasın.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0"))
	float FlasYuzIsikSiddeti = 30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "10"))
	float FlasYuzIsikYaricap = 80.0f;

	// Jumpscare süresince kızın materyalindeki Parlaklik değeri (bitince eski değere döner).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0"))
	float FlasYuzParlaklik = 1.8f;

	// ===== GÖRÜNÜM: siluet, alttan ışık, hit-stop, dolly zoom, gözler, saç dalgası, seçici renk =====
	// (Hepsi deneme-yanılma için ayrı ayrı kapatılabilir/ayarlanabilir; konsol: mahzen.JsGorunum 0 hepsini kapatır.)

	// Flaş 1: şimşek KIZIN ARKASINDA çakar, kız simsiyah siluet olur (yüz görünmez). Sonraki flaşta önden aydınlanır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	bool bFlasSiluet = true;
	// Siluet flaşında şimşeğin kızın kaç cm arkasında olduğu ve fenerin çarpanı (0 = tam siluet).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasSiluetArka = 90.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0", ClampMax = "1"))
	float FlasSiluetFener = 0.1f;

	// Yüz kameraya yapışırken YÜZÜN ORTASI (burun/göz arası) kamera eksenine otursun diye kızın baş kemiği bu kadar cm
	// AŞAĞI kaydırılır (baş kemiği ağız hizasında, yüz ortası ~4 cm üstünde). Yüz kadrajda çok yukarıdaysa artır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzAsagiOfset = 4.0f;

	// Hemşire mesh'i (28.11): yüzün ortasının (göz arası) baş kemiğine göre konumu, kızın yönünde (cm, dünya). Ölçüldü: ~9 cm önde, ~5 cm yukarıda.
	// FlasYuzMerkezKullan açıkken yüzün ortası kameranın tam önüne, FlasYuzMerkezMesafe cm uzağa oturur (FlasYapismaMesafe/FlasYuzAsagiOfset yerine).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	bool bFlasYuzMerkezKullan = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzMerkezOn = 9.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzMerkezYukari = 5.0f;
	// Hemşire baş kemiği (head) yerel uzayında: yüz ortası, yüzün baktığı yön ve yüzün yukarısı (editörde ölçüldü; kemik X ekseni yukarı, Y ekseni ileri).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	FVector FlasYuzYerelKonum = FVector(6.183, 9.624, 0.0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	FVector FlasYuzYerelIleri = FVector(0.0639, 0.998, 0.0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	FVector FlasYuzYerelYukari = FVector(0.998, -0.0639, 0.0);

	// Devour tarzı kafa savrulması (yüz kameraya yapışırken): açılar derece (kamera ekseninde), konum cm, frekans Hz.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzSalYaw = 40.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzSalRoll = 26.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzSalPitch = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzSalKonum = 6.0f;
	/** Devour: gözler ekran yüksekliğinin ~%57'sinde (ortanın altında), çene ekranın altına taşar; yüz hedefi bu kadar cm aşağı alınır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzMerkezAsagi = 2.8f;
	/** Yüz kameraya "şak diye" yapışır (Devour: kesme ile ani giriş): yapışma ilerlemesi bu çarpanla hızlandırılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzYapismaHizi = 8.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzSalHz = 5.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzMerkezMesafe = 24.0f;

	// Beklenti evresinde (şimşekten önce) eski gerilim sesleri (JS_OnUgultu + JS_Beklenti) çalsın mı. Flaş stilinde KAPALI.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sira")
	bool bFlasOnSes = false;

	// Yüz ışığı kameranın bu kadar cm ALTINDA durur (alttan ışık = klasik korku yüzü).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasYuzIsikAsagi = 10.0f;

	// Son flaşın başında bu kadar saniye kare "donar" (sarsıntı yok), sonra sarsıntı ve renk ayrışması patlar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0"))
	float FlasHitStop = 0.05f;
	// Vuruş anında renk ayrışması (chromatic aberration) tepe değeri; sonra FlasFringe'e iner. (Yüksek değer ekran kenarlarında renkli çerçeve yapar.)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0"))
	float FlasFringeVurus = 2.0f;

	// Vuruş anlarında (ilk flaş ve son flaşın vuruşu) kısa renk kontrastı darbesi: düz beyaz flaş yerine yüksek kontrast.
	// 1 = darbe yok. Fotosensitivite (FlasAzalt) açıkken uygulanmaz. Yalnız görünüm katmanı (mahzen.JsGorunum) açıkken.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "1.0", ClampMax = "2.0"))
	float FlasKontrastVurus = 1.25f;

	// Kız bize SALDIRIYOR gibi: yüzü kameraya tam dönük (yatay + dikey), son flaşta bu kadar derece öne eğilir.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasSaldiriEgim = 12.0f;

	// Jumpscare süresince yakın kırpma düzlemi (cm; varsayılan 10): yüz kameraya tam yapışınca kırpılmasın. 0 = dokunma.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0"))
	float FlasYakinKirpma = 3.0f;
	// Dolly zoom: son flaş/boğmada görüş açısı bu kadar derece genişler (arka plan uzar).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasFovArtis = 20.0f;

	// Gözler: saç aralığında yalnız flaşta (ve gece görüşü patlamasında) parlayan iki nokta. Konum KIZ MESH UZAYINDA
	// (UE cm; yan x, ön y, yükseklik z; baş kemiği ~z=348). Yeri deneme-yanılmayla ayarla.
	// KAPALI (kullanıcı: "oyuncak gibi oluyor"). Referans modelde de gözler saç arkasında; yüzü alttan görmek daha iyi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	bool bFlasGozler = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasGozYan = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasGozOn = 22.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	float FlasGozYuk = 365.5f;
	// Göz yarıçapı (DÜNYA cm; gerçek göz ~0.6) ve parlaklık (emisif çarpan).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0.05"))
	float FlasGozYaricap = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0"))
	float FlasGozSiddet = 8.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	FLinearColor FlasGozRengi = FLinearColor(0.85f, 0.92f, 1.0f, 1.0f);

	// Saç/elbise dalgası: jumpscare süresince materyaldeki DalgaGuc parametresi (materyalde yoksa etkisiz).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0"))
	float FlasSacDalga = 1.0f;

	// Seçici renk: görüntü soluk-soğuk, yalnız kırmızı (kan) canlı kalır (post-process materyali /Game/Jumpscare/M_PP_SeciciKirmizi).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0", ClampMax = "1"))
	float FlasSeciciRenk = 0.0f;   // şimdilik KAPALI (renkli çerçeve şüphesi); 0.6-1.0 ile açılır
	// Yere düşerken alan derinliği: kız net, kenarlar bulanık (f-stop; küçük = daha bulanık).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0.5"))
	float FlasDusmeDofFstop = 1.4f;

	// Gece görüşü patlaması: fener kız yakınken söndüğü kısa anlarda ekran yeşilimsi kamera görüntüsüne düşer, gözler parlar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum")
	bool bGeceGorusu = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Gorunum", meta = (ClampMin = "0.05"))
	float GeceGorusuSure = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0", ClampMax = "2"))
	float FlasBogmaKan = 0.6f;

	// Boğma evresinde kamera sarsıntısı (derece) ve sona doğru yukarı kalkma (pitch derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasBogmaSarsinti = 2.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasBogmaPitch = 14.0f;

	// Başlamadan önce ortam sesi kısılır, HUD gizlenir, fener titrer (sn).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasOnSure = 1.0f;

	// Flaş süreleri (sn). Hiçbiri 0.3'ü aşmamalı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0.02", ClampMax = "0.3"))
	float FlasSure1 = 0.28f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0.02", ClampMax = "0.3"))
	float FlasSure2 = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş", meta = (ClampMin = "0.02", ClampMax = "0.3"))
	float FlasSure3 = 0.3f;

	// Flaşlar arası zifiri karanlık (sn).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasAra = 0.25f;

	// Kızın kameradan uzaklığı (cm): flaş 1 / 2 / 3.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasMesafe1 = 280.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasMesafe2 = 150.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasMesafe3 = 34.0f;

	// Flaş boyunca fener şiddeti çarpanı (loş: yüz yanmasın).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasFenerCarpan = 0.35f;

	// Yandan (yüzün önünden değil) vuran kırmızı ışık: şiddet / yarıçap / yan ve dikey kaçıklık / öne mesafe.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasKanSiddeti = 1800.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasKanYaricap = 450.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasKanYan = 70.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasKanDikey = 15.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasKanOn = 20.0f;

	// Flaş 3 kamera sarsıntısı (derece), roll (derece), vinyet başı/sonu, kromatik sapma.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasSarsintiAci = 2.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasRollAci = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasVinyetBas = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasVinyetSon = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasFringe = 1.0f;

	// Flaş 3'te yüz titremesi: frekans (Hz) ve yaw genliği (derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasYuzHz = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasYuzYaw = 6.0f;

	// Siyah ekranda YOU DIED'a kadar bekleme (sn) ve kulak çınlaması süresi (sn).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasOluSure = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasCinlamaSure = 2.0f;

	// Flaş 1 / 2 darbe sesi seviyesi ve flaş 2 perdesi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasVurusSeviye1 = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasVurusSeviye2 = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasVurusPerde2 = 0.7f;

	// Flaşlarda kızın duruşu: kollar yanda aşağıda (normal duruş). Boşsa /Game/Jumpscare/AS_Kiz_Normal yüklenir.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	TObjectPtr<class UAnimSequenceBase> NormalAnimasyonu = nullptr;

	// Duvar/engel varsa kız bunun içine girmesin: bakış yönünde bu kadar (cm) iz sürülür,
	// mesafeler engelin FlasDuvarPayi kadar önüne sıkıştırılır (en yakın FlasEnYakin).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasIzUzunlugu = 400.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasDuvarPayi = 30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Flaş")
	float FlasEnYakin = 30.0f;

	// Açıksa sahnedeki GERÇEK kız kullanılır: kızın kendisi flaşlarda 300/150/60 cm'ye ışınlanır (rig mesh'i yok).
	// Işık kaynağı fener yerine ŞİMŞEK'tir; her flaşta gök gürültüsü çalar.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	bool bFlasGercekKiz = true;

	// Şimşek ışığı (soğuk beyaz-mavi): oyuncunun üstünde ve yanında, kıza doğru vurur.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	FLinearColor FlasSimsekRengi = FLinearColor(0.72f, 0.83f, 1.0f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekSiddeti = 70000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekYaricap = 3200.0f;
	// Büyük şimşek: 1. flaşta ışık şiddeti ve bloom çarpanı (gerçek şimşek gibi sahneyi bir an gündüze çevirir).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekCarpan1 = 3.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekBloom1 = 3.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekYukari = 140.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekYan = 90.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekGeri = 40.0f;
	// Çakma sırasında ışığın titreşimi (0 = düz, 1 = çok titrek) ve bloom parlaması.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekTitrek = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasSimsekBloom = 1.6f;
	// Gök gürültüsü seviyesi: flaş 1 / 2 / 3.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasGurSeviye1 = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasGurSeviye2 = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasGurSeviye3 = 1.0f;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> FlasSimsek = nullptr;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USoundBase>> FlasSimsekSesleri;
	FVector FlasYon = FVector::ForwardVector;
	FVector FlasOyuncuXY = FVector::ZeroVector;
	float FlasZ = 0.0f;
	void FlasKizYerlestir(float Mesafe, float EkYaw, float Yapisma);
	FName FlasBasKemik = NAME_None;
	/** Jumpscare yüz morph'ları (çene/göz/kaş) açık mı: kapanışta sıfırlanır. */
	bool bYuzMorphAcik = false;

	// ---- Yeni jumpscare sahnesi (MahzenJumpscareAyar; yeni RPC yok, tamamen yerel sunum) ----
	void YeniSahneGuncelle(float DeltaTime);
	void YsPozSec();
	void YsYuzKilitle(class UCameraComponent* Kamera, class APlayerController* PC, float Ilerleme, const FRotator& EkSallanma, const FVector2D& EkKayma, float EkOlcek);
	void YsKureKaldir();
	float YsSonMesafe = 20.0f;
	/** Fiziksel başlangıç: sahne başladığındaki gerçek yüz konumu/duruşu. */
	bool bYsBasYakalandi = false;
	FVector YsBasYuz = FVector::ZeroVector;
	FQuat YsBasSu = FQuat::Identity;
	FQuat YsBasAktorQ = FQuat::Identity;
	/** Kırmızı iris diskleri (yalnız jumpscare sahnesinde). */
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> YsIrisler;
	void YsIrisleriGuncelle(const FTransform& BasT, const FVector& KamKonum);
	void YsIrisleriKaldir();
	/** Jumpscare kafa animasyonu (null: kullanılmıyor) ve o anki animasyon zamanı (sn). */
	UPROPERTY(Transient) TObjectPtr<class UAnimSequence> YsAnimSeq;
	float YsAnimTc = 0.0f;
	UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> YsKaranlikKure;
	UPROPERTY(Transient) TObjectPtr<class UDirectionalLightComponent> YsYuzDirIsik;
	UPROPERTY(Transient) TObjectPtr<class UCurveVector> YsDonusEgri;
	UPROPERTY(Transient) TObjectPtr<class UCurveVector> YsKonumEgri;
	UPROPERTY(Transient) TObjectPtr<class UCurveFloat> YsCeneEgri;
	float YsGenlikCarpani = 1.0f;
	float YsOncekiSin = 0.0f;
	void YsSesDuzeyi(float Duzey);
	float YsSonrakiPozSn = 0.f;
	int32 YsSonPoz = -1;
	FRotator YsPozRot = FRotator::ZeroRotator;
	FVector2D YsPozKayma = FVector2D::ZeroVector;
	float YsPozOnArka = 0.f;
	float YsBulanikKalan = 0.f;
	bool bYsSahneBasladi = false;
	bool bYsVurusCaldi = false;
	int32 YsPozSayac = 0;
	int32 YsAsiriAra = 4;
	bool bYsZamanDonuk = false;
	bool bYsDebugKapali = false;
	bool bYsEskiDebug = true;
	bool bYsSesKisik = false;
	float YsCiglikBitis = 0.f;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> FlasVurusG;

	// Kızın yüzü kameraya tam dönük durur; mesh'in yüz ekseni kayıksa buradan düzeltilir (derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasYuzYawOfset = 0.0f;
	// Flaş 3'ün sonunda yüz kameraya yapışır: baş kemiğinin kameraya uzaklığı (cm) ve yapışmanın başladığı oran (0-1).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasYapismaMesafe = 22.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasYapismaBaslangic = 0.08f;
	// Jumpscare vuruşunun (CC0 korku vuruşu katmanı) flaş 3'teki seviyesi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Şimşek")
	float FlasVurusGSeviye = 1.0f;

	float FlasM1 = 300.0f;
	float FlasM2 = 150.0f;
	float FlasM3 = 60.0f;

	// Ayarlar ekranından çağrılır: "Flaşları azalt" (flaş sayısı 1, ışık geçişleri yumuşar). Kalıcıdır.
	UFUNCTION(BlueprintCallable, Category = "Jumpscare|Flaş")
	static void FlasAzaltAyarla(bool bAzalt);

	UFUNCTION(BlueprintPure, Category = "Jumpscare|Flaş")
	static bool FlasAzaltMi();

	/** TEST (yalnız non-shipping): jumpscare seslerinin ve zamanlamalarının süre raporunu loga yazar (mahzen.JsSureRapor). */
	void JsSureRaporuYaz();

	// Herhangi bir jumpscare evresi (bekleme, halüsinasyon, flaş, boğma, düşme) sürüyor mu.
	bool JumpscareAktifMi() const { return bFlasAktif || bJumpscareAktif || bDusuyor || bJumpscareBekliyor || bFlasDusmeyeGecti; }

	// Gözleri kısa süre parlatır (gece görüşü patlaması). Yerel makinede çağrılır (UFenerPili).
	void GozParlat(float Sure);

	// Doluysa kız ağzını HİÇ açmaz: kapalı mesh'e geçilmez, ağız morph'u uygulanmaz.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	bool bAgizHepKapali = true;

	// Boğma evresinde oynayan poz (kollar/parmaklar oyuncunun boynunu kavrar). Boşsa yol sabitinden yüklenir.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Boğma")
	TObjectPtr<class UAnimSequenceBase> BogmaAnimasyonu = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> JsBogmaSesi = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> JsDusmeSesi = nullptr;

	bool bBogmaSesiCaldi = false;

	// --- KOL ANİMASYONU (kameraya uzanıp tutma) ---

	// Jumpscare anında korku rig'inde oynayacak animasyon (AS_Uzanma_Doll gibi).
	// Boşsa bileşenin kendi AnimationData'sındaki animasyon kullanılır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Animasyon")
	TObjectPtr<UAnimSequenceBase> KorkuAnimasyonu = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Animasyon")
	float KorkuAnimHizi = 1.0f;

	// Animasyonun hangi saniyesinden başlasın (kollar en açık olduğu kareye atlamak için).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Animasyon")
	float KorkuAnimBaslangici = 0.0f;

	// true = animasyon o karede dondurulur (poz olarak kullanılır).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Animasyon")
	bool bKorkuAnimDondur = false;

	// --- YAPIŞMA (yüzün kameraya saldırması) ---

	// Kız bu mesafede belirir (burnumuzun dibi). Kafa kemiği referans alınır;
	// yüzün yüzeyi bundan ~26 birim daha yakındır, yakın kırpma düzlemi 10 birim.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float YuzBaslangicMesafesi = 85.0f;

	// Belirdikten sonra kolların kavradığı mesafeye oturma süresi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float YapismaSuresi = 0.10f;

	// Kollar kameraya kenetlenirken beklediği mesafe.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float YuzKavramaMesafesi = 72.0f;

	// Kavradıktan kaç saniye sonra bizi kendine çeksin.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float CekmeGecikmesi = 0.16f;

	// Çekmenin süresi. Kısa = daha sert hamle.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float CekmeSuresi = 0.13f;

	// Çekmenin ivmelenmesi (1 = doğrusal, büyük = sona doğru patlar).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float CekmeIvmesi = 3.0f;

	// Çekme sonunda bu kadar daha yaklaşıp geri yaylanır (çarpma hissi).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Yapisma")
	float CekmeTasmasi = 6.0f;

	// --- SALLAMA (kollarıyla kamerayı tutup sarsması) ---

	// Kamera BİLEŞENİNİ sallar. Mesh kameranın çocuğu olduğu için yüz ekranda sabit
	// kalır, sarsılan dünya olur — yani bizi o sallıyormuş gibi görünür.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	bool bSallama = true;

	// Açısal genlik (derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float SallamaAci = 7.0f;

	// Konumsal genlik (birim).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float SallamaKayma = 6.0f;

	// Saniyedeki sallama sayısı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float SallamaFrekans = 6.0f;

	// 0 = hiç sönmez, 1 = süre sonunda tamamen durur.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float SallamaSonmeOrani = 0.3f;

	// Bağırma hissi: yüzün kendi yüksek frekanslı titremesi (derece).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float TitremeAci = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	float TitremeFrekans = 22.0f;

	// Jumpscare boyunca oyuncunun bakış/hareket girdisini kilitle (kafasını tutuyor).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Sallama")
	bool bBakisiKilitle = true;

	// --- BAĞIRMA (ağız morph target'ı) ---

	// Blender'da açılan ağzın morph target adı. Mesh'te yoksa sessizce atlanır.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	FName AgizMorphAdi = TEXT("AgizAcik");

	// 1.0 = tam açık (dudaklarda ~4 cm). 0 = kapalı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float AgizAcikligi = 1.0f;

	// Ağzın açılma süresi (saniye).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float AgizAcilmaSuresi = 0.10f;

	// Ağız bu saniyede açılmaya başlar; çekme anıyla aynı olsun diye ayrı tutuldu.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float AgizGecikmesi = 0.16f;

	// Çığlık bu saniyede çalar (0 = jumpscare başlar başlamaz).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float CiglikGecikmesi = 0.14f;

	// Bağırırken ağzın nabız gibi titremesi (0 = sabit açık).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float AgizTitresimMiktari = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Bagirma")
	float AgizTitresimFrekans = 9.0f;

	// Sahneyi karart (otomatik pozlama kaydırması; negatif = daha karanlık).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float PozlamaDusurme = -1.3f;

	// --- YERE DÜŞME ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	bool bDusmeAktif = true;

	// Yavaş devrilme (sn): kullanıcı jumpscare'in tamamını görebilsin diye uzun.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	float DusmeSuresi = 2.6f;

	// Negatif = sola devrilme.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	float DusmeRoll = -82.0f;

	// Negatif = yere doğru bakma.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	float DusmePitch = -28.0f;

	// Kameranın ne kadar aşağı ineceği.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	float DusmeYuksekligi = 75.0f;

	// Sola savrulma miktarı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Dusme")
	float DusmeYanKayma = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	TSubclassOf<UCameraShakeBase> SarsintiSinifi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float SarsintiSiddeti = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	USoundBase* CiglikSesi = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float CiglikSesSiddeti = 1.0f;

	// Jumpscare anında ekrana basılan kan lekeleri; kararma sırasında birlikte söner.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	TSubclassOf<UUserWidget> KanWidget;

	// Karanlık koridorda yüz siyah bir lekeye dönüşmesin diye dolgu ışığı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	bool bIsikTakviyesi = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float IsikYogunlugu = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float IsikYaricapi = 1200.0f;

	// Dolgu ışığının kameradan ileri mesafesi.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float IsikOnMesafe = 55.0f;

	// Negatif = alttan aydınlatma; ağız boşluğunu ve göz çukurlarını belirginleştirir.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float IsikDikeyOfset = -22.0f;

	// --- JUMPSCARE IŞIKLARI (sadece jumpscare anında yaratılır, sonunda silinir) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	bool bJumpscareIsiklari = true;

	// Çene altından vuran koyu kan kırmızısı anahtar ışık.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	FLinearColor KanIsikRengi = FLinearColor(0.60f, 0.025f, 0.015f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float KanIsikSiddeti = 9000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float KanIsikYaricapi = 400.0f;

	// Kameradan ileri / dikey ofset (negatif dikey = çene altı).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float KanIsikOn = 42.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float KanIsikDikey = -34.0f;

	// Kamera hizasından dişlerin sivriliğini parlatan soğuk morg mavisi kontur ışığı.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	FLinearColor MorgIsikRengi = FLinearColor(0.35f, 0.58f, 0.95f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float MorgIsikSiddeti = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float MorgIsikYaricapi = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float MorgIsikOn = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare|Isik")
	float MorgIsikDikey = 8.0f;

	// Arka planı bulanıklaştırma (alan derinliği). Yüz net kalır.
	// DİKKAT: 0.4/150 gibi agresif değerler yüzü de bulanıklaştırıyor; yumuşak tutuldu.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	bool bBlurAktif = true;

	// Küçük değer = daha güçlü bulanıklık.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float BlurFStop = 2.0f;

	// Büyük değer = daha güçlü bulanıklık.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jumpscare")
	float BlurSensorGenisligi = 70.0f;

	// Yakalanma anında çağrılır: yüzü kadraja oturtur, sarsar, çığlık atar, arkayı blurlar.
	// Çok oyunculuda yalnız sunucuda çağrılır: kurbanı seçici belirler, kız durur ve herkese duyurulur.
	UFUNCTION(BlueprintCallable, Category = "Jumpscare")
	void JumpscareBaslat();

	// Gecikme (JumpscareGecikmeSn) dolunca asıl jumpscare'i başlatır.
	void JumpscareBaslatAsil();
	bool bJumpscareBekliyor = false;
	FTimerHandle JumpscareGecikmeTimer;

	// Yalnız kurbanın kendi ekranında jumpscare sunumu oynar; herkes için kızı gizler.
	UFUNCTION(NetMulticast, Reliable)
	void MulticastJumpscare(APawn* Kurban);

	// Kurban izleyici olunca o ekranda kalan jumpscare artıklarını (kan, ışık, zamanlayıcı) temizler.
	UFUNCTION(BlueprintCallable, Category = "Jumpscare")
	void JumpscareYerelTemizle();

	// Sunucuda: yakalamadan sonra hayatta oyuncu varsa kızı yeniden sahneye ve yürüyüşe döndürür.
	UFUNCTION(BlueprintCallable, Category = "Jumpscare")
	void KizDevamEt();

	// Ölüm koşulu (Blueprint OlumKontrolBP'de AND'lenir): kızın başı ve gövdesi oyuncunun kadrajının içinde
	// (kenarlara pay bırakılır) VE yüzü oyuncuya dönük (göz göze) ise true. Hayalet'e soluyorken false.
	UFUNCTION(BlueprintPure, Category = "Olum")
	bool KizYuzuGorunuyorMu(AActor* HedefAktor) const;

	// Hayalet moduna geçerken/çıkarken kızı yavaş yavaş soldurur/belirtir (sunucu). Mod değişince BP artık gizlemiyor.
	void HayaletGorunurlukGuncelle(float DeltaTime);
	// Yakındaki kızın beyaz elbisesi fenerle patlayıp dev "bulut" (bloom) yapıyordu: mesafeye göre parlaklık kıs (yerel, her makine).
	void KizParlaklikGuncelle();
	// Agresif modda kız hedefi görmediği anlarda BP'nin yavaş "devriye" hızına (DevriyeHizi) düşmesini engeller:
	// MaxWalkSpeed en az TakipHizi olur (sunucu). `mahzen.AgresifHizKoru 0` ile kapatılır.
	void AgresifHizKoru();
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> KizParlakMID = nullptr;
	// Co-op: Hayalet geçişi durumu (replike). Sunucu mod değişince yazar; istemci OnRep + Tick ile aynı fade'i yerel hesaplar.
	UPROPERTY(ReplicatedUsing = OnRep_HayaletGecis)
	FHayaletGecis HayaletGecis;
	// Sunucuda kız gizli mi. İstemcide BeginPlay/BP kızı yeniden görünür yapabiliyor; bHidden değişmediği için ağdan düzelmiyordu.
	UPROPERTY(Replicated)
	bool bSunucudaGizli = false;
	UFUNCTION()
	void OnRep_HayaletGecis();
	float HayaletGecisGorunurluk() const;   // HayaletGecis'ten o anki görünürlük (0..1), her makinede aynı
	float SunucuZamani() const;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	float HayaletGorunurluk = 1.0f;
	bool bHayaletGizledi = false;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInterface> KizOrijinalMat = nullptr;
	/** 11.12: kızın mesh'i çok yuvalı (ZombieFemale: 6 yuva); solma bütün yuvalara uygulanır, asılları burada. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInterface>> KizOrijinalMatlar;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> KizSoluklasmaMID = nullptr;

	// Yalnız kurbanın kendi ekranında: ilk can gittikten sonra aynı yerden devam etmek için jumpscare'in
	// bıraktığı her şeyi (kamera, yüz, ışık, kan, HUD, girdi kilidi, kararma) geri alır.
	void YerelYenidenDog();

	// Sunucuda: kızı verilen konumdan en az MinMesafe (cm) uzaktaki erişilebilir bir noktaya ışınlar
	// (yeniden doğan oyuncu, yanında bekleyen kıza tekrar yakalanmasın).
	void KizUzaklastir(const FVector& Konum, float MinMesafe);

	// --- ANA FONKSİYONLAR ---
	UFUNCTION(BlueprintCallable, Category = "Functions")
	void Sayacim();

	UFUNCTION(BlueprintCallable, Category = "Functions")
	void ModHesapla(Ekaraktermodlari& secilenmod);

	UFUNCTION(BlueprintCallable, Category = "Functions")
	void agresif();

	UFUNCTION(BlueprintCallable, Category = "Functions")
	void takipci();

	UFUNCTION(BlueprintCallable, Category = "Functions")
	void hayalet();

private:
	FTimerHandle SayacTimerHandle;
	FTimerHandle AgresifTimerHandle;
	FTimerHandle TakipciTimerHandle;
	FTimerHandle HayaletTimerHandle;
	FTimerHandle JumpscareTimerHandle;
	FTimerHandle OlumEkraniTimerHandle;
	FTimerHandle DonguTimerHandle;
	void DonguZamanla(float Gecikme);

	// Beklenti evresi (fener titremesi) ve sonrasında jumpscare'in başlaması.
	FTimerHandle OnIsaretTimer;
	float KameraTabanFov = 90.0f;
	void JumpscareOnIsaret(APawn* Kurban);

	// --- Jumpscare sesleri (üretici: SesKaynak/ses_uret_jumpscare.py; boşsa yollardan yüklenir) ---
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsHitSesi;
	// Beklenti fazında (1 sn) yükselen gerilim sesi: SesKaynak/ses_gerilim.py -> /Game/Audio/Jumpscare/JS_Beklenti
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsBeklentiSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsSubSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsTizSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsCeneSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsCinlamaSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TObjectPtr<class USoundBase> JsOnUgultuSesi;
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TArray<TObjectPtr<class USoundBase>> JsCiglikSesleri;
	/** 30.12: vuruş + çığlık + bas tek dosyada, hepsi ilk karede. Boşsa eski katmanlı sesler çalar. */
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses")
	TArray<TObjectPtr<class USoundBase>> JsBamSesleri;

	// Beklenti ve jumpscare süresince diğer seslerin kalacağı seviye (0.1 ≈ -20 dB).
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float JsDuckOrani = 0.1f;

	// Ses kuyruğu: sesler ani kesilmesin. Siyaha kesilirken (kısa bitiş) ve temizlikte (devrilme/ölüm ekranı/yeniden doğuş) fade-out süresi (sn).
	// 0 = eski davranış (ani Stop). Kısa kesme bilerek kısa tutulur: "birden sessizlik + kulak çınlaması" hissi korunur.
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float JsKesmeSonumSn = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float JsTemizleSonumSn = 0.6f;

	// Kulak çınlaması (JS_Cinlama, ≈3,9 kHz sabit ton) seviyesi. Tasarım gereği KALIR ama kulak yorgunluğu/erişilebilirlik için
	// 0,55'ten 0,40'a (~−2,8 dB) çekildi; ayar menüsündeki jumpscare ses seviyesi çarpanı da bunun üstüne uygulanır.
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ses", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float JsCinlamaSeviyesi = 0.40f;

	// Scare tipleri (ses + zamanlama). Boşsa mevcut A/B varyantı (OyunVaryant) aynen çalışır; doluysa üstüne bir tip seçilir
	// (art arda aynı tip seçilmez). Replike değil.
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Varyant")
	TArray<FJsVaryantAyari> JsVaryantlar;

	int32 VaryantIndeksi = -1;
	int32 SonVaryantIndeksi = -1;
	USoundBase* AktifBeklentiSesi() const;
	USoundBase* AktifVurusSesi() const;

	// Çene yana kayması (asimetri): Blender'da eklenen `CeneKayma` morph'u, ağız açılırken devreye girer.
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ritim")
	FName CeneKaymaMorphAdi = TEXT("CeneKayma");

	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ritim")
	float CeneKaymaMiktari = 0.7f;

	// Gözbebeği vuruştan sonra bu orana kadar küçülür (iğne ucu bakış).
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Goz")
	float GozbebegiSonOran = 0.45f;

	// Yüz materyalinin `Bozulma` parametresinin 0→1 dolma süresi (vuruştan sonra, sn).
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ritim")
	float BozulmaSuresi = 0.6f;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> YuzMID;

	// Kamera roll (dutch) en çok kaç derece; yön her seferinde rastgele.
	UPROPERTY(EditAnywhere, Category = "Jumpscare|Ritim")
	float JumpscareRoll = 5.0f;

	// Çalışma zamanı: seçilen varyant ve ona göre kayan zamanlar.
	int32 OyunVaryant = 0;
	int32 SonVaryant = -1;
	int32 OlumSayaci = 0;
	float EfGozAni = 0.18f;
	float EfAgizGecikmesi = 0.18f;
	float EfCiglikGecikmesi = 0.18f;
	float EfSure = 1.3f;
	float DutchRollEf = 0.0f;
	bool bCeneCaldi = false;
	TMap<TWeakObjectPtr<class UAudioComponent>, float> KisKayit;

	void VaryantSec();
	void HudGizle();
	void WidgetBilesenleriniGizle();
	// Etkileşim ipucu (BPC_EtkilesimVurgu) her karede widget'ı yeniden yarattığı için süpürme yetmiyor: kaynağı durdur.
	void EtkilesimBilesenleriniDurdur(APawn* Kurban, bool bDurdur);
	TArray<TWeakObjectPtr<UActorComponent>> DurdurulanBilesenler;   // dünyadaki WidgetComponent'ler ("Q Aç" gibi 3B etkileşim yazıları)
	TArray<TWeakObjectPtr<class UWidgetComponent>> GizlenenWidgetBil;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> GozIsigi = nullptr;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> KanSicramaMID;
	void SesKis(bool bKis);
	void JsSesleriYukle();
	void JsSesCal(class USoundBase* Ses, float Seviye);   // mahzen.JumpscareDongu test döngüsü

	UPROPERTY()
	UUserWidget* KanWidgetOrnegi = nullptr;

	// Yere düşme ve sonrasındaki kararma (Tick ile sürülür).
	bool bDusuyor = false;
	float DusmeGecen = 0.0f;
	bool bKarartiyor = false;
	float KarartmaGecen = 0.0f;
	TWeakObjectPtr<UCameraComponent> DusenKamera;

	// Düşme sırasında kameradan koparılan korku mesh'inin eski bağı (yeniden doğunca geri takılır).
	TWeakObjectPtr<USceneComponent> KorkuEbeveyn;
	FTransform KorkuGoreliDonusum = FTransform::Identity;

	// Jumpscare süresince gizlenen HUD widget'ları ve eski görünürlükleri (yeniden doğunca geri açılır).
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> GizlenenHud;
	FRotator DusmeBaslangicRot = FRotator::ZeroRotator;
	FVector DusmeBaslangicKonum = FVector::ZeroVector;
	void DusmeyeBasla();

	// Jumpscare sürüşü (yaklaşma + sallama, Tick ile).
	bool bJumpscareAktif = false;
	float JumpscareGecen = 0.0f;
	TWeakObjectPtr<UCameraComponent> KorkuKamera;
	TWeakObjectPtr<USkeletalMeshComponent> KorkuMesh;
	FRotator KameraTabanRot = FRotator::ZeroRotator;
	FVector KameraTabanKonum = FVector::ZeroVector;
	bool bCiglikCaldi = false;
	bool bMeshDegisti = false;

	// Jumpscare anında yaratılan iki ışık (bitince yok edilir).
	UPROPERTY()
	TObjectPtr<UPointLightComponent> KanIsigi = nullptr;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> MorgIsigi = nullptr;

	UPointLightComponent* IsikYarat(USceneComponent* Ebeveyn, const FLinearColor& Renk,
		float Siddet, float Yaricap);
	void JumpscareIsiklariniKaldir();

	// Jumpscare gözleri (mesh bileşeninin çocukları; bitince yok edilir).
	UPROPERTY()
	TArray<TObjectPtr<class UStaticMeshComponent>> GozBilesenleri;

	UPROPERTY()
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> GozMIDler;

	void GozleriKur(USkeletalMeshComponent* Korku);
	void GozleriKaldir();

	// Jumpscare'in o anki mesafesi (beliriş → kavrama → çekme).
	float MesafeHesapla(float Gecen) const;

	// Korku mesh'ini kafası verilen mesafede kameraya bakacak şekilde dünyada kurar.
	void KorkuMeshiYerlestir(float Mesafe, const FRotator& EkRot);

	// korkunoktası rig'indeki mesh'i bulur (önce Arrow'a bağlı olan, sonra ada göre).
	USkeletalMeshComponent* KorkuMeshiBul(APawn* OyuncuPawn) const;

	// Kafa kemiğinin referans pozdaki bileşen-uzayı konumu.
	FVector KafaKemigiYerelKonum(USkeletalMeshComponent* Bilesen) const;

	void JumpscareBitir();

	void KizBeyniniDurdur();
	void JumpscareYerel(APawn* Kurban);

	// Bu ekranda jumpscare yiyen yerel oyuncu (OlumEkraniGoster / DusmeyeBasla bunu kullanır).
	TWeakObjectPtr<APlayerController> YerelPC;
	TWeakObjectPtr<APawn> YerelKurban;

	// --- Flaş jumpscare çalışma durumu ---
	void FlasYerelBaslat(APawn* OyuncuPawn);
	void FlasGuncelle(float DeltaTime);
	void FlasTemizle();
	void FlasSesCal(USoundBase* Ses, float Seviye, float Perde);
	void JumpscareYerelSec(APawn* OyuncuPawn);
	bool bFlasAktif = false;
	bool bFlasSiyah = false;
	bool bFlasKesildi = false;
	bool bFlasAzaltOturum = false;
	bool bFlasDusmeyeGecti = false;   // uzun bitiş: boğma bitti, devrilme başladı (FlasTemizle ölüm ekranında yapılır)
	void JumpscareOnIsaretDevam(APawn* Kurban);   // halüsinasyondan sonra: HUD/ses kısma + beklenti + şimşek
	FTimerHandle HalusinasyonOnTimer;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> FlasYuzIsigi = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> KizMID = nullptr;
	float KizParlaklikOnceki = 1.0f;
	// Gözler (yerel, jumpscare/gece görüşü için), seçici renk blendable'ı ve dolly zoom taban değerleri.
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UStaticMeshComponent>> FlasGozler;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> FlasGozMID = nullptr;
	FTimerHandle GozParlatTimer;
	void FlasGozleriKur();
	void FlasGozleriGoster(bool bGoster);
	void FlasSeciciRenkAyarla(UCameraComponent* Kamera, float Agirlik);
	bool bFlasDofAcik = false;
	bool bKizKanalDegisti = false;      // kızın mesh'i ışık kanalı 1'e de alındı (yüz ışığı yalnız ona vurur)
	bool bYakinKirpmaDegisti = false;   // r.SetNearClipPlane jumpscare için düşürüldü
	int32 FlasSonPencere = -2;
	int32 FlasSonCiglik = -1;
	float FlasGecen = 0.0f;
	float FlasIsik = 0.0f;
	float FlasRollIsaret = 1.0f;
	float FlasSpotSiddet = 0.0f;
	bool bFlasSpotGorunur = false;
	bool bFlasSpotKanal1 = false;
	TWeakObjectPtr<class USpotLightComponent> FlasSpot;
	TArray<TWeakObjectPtr<UPointLightComponent>> FlasKapatilanIsiklar;
	TArray<TWeakObjectPtr<class UAudioComponent>> FlasSesleri;
	TWeakObjectPtr<class UAudioComponent> FlasCinlama;
	FTimerHandle FlasCinlamaTimer;

	bool bOyunBitti = false;

	void AgresifHareketEt();
	void TakipciHareketEt();
	void HayaletHareketEt();

	void WidgetGoster(const FString& Metin);
	void WidgetKaldir();

	void MesafeKontrolEt();
	void OlumEkraniGoster();
};