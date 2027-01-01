#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "KizHedefSecici.h"
#include "OyunSonu.h"
#include "EtkilesimSunucu.generated.h"

/**
 * Oyuncunun (pawn) dünyadaki nesnelerle etkileşimini sunucuya taşır.
 *
 * Çok oyunculuda kapıyı açmak, mührü kapatmak gibi işler SUNUCUDA çalışmalı:
 * anahtar kontrolü, kapı durumu, kızın duyması hep sunucudadır. Oyuncunun tuşu
 * ise kendi bilgisayarında çalışır. Bu bileşen o köprüdür:
 *
 *  1) İstemci `KapiyiKullan(Kapi)` çağırır → `ServerOlayCagir` RPC'si sunucuya gider.
 *  2) Sunucu kapının aynı adlı Blueprint olayını (custom event) çalıştırır
 *     (Blueprint mantığı değişmez; sunucuda, etkileşen pawn'ı bilerek çalışır).
 *  3) Sunucu aynı olayı istemcilere de yayar (ses/animasyon her ekranda olsun).
 *  4) Sunucu olayı kızın hedef seçicisine bildirir (`UKizHedefSecici::OlayBildir`).
 *
 * Tek oyunculuda (yetki zaten yerelde) RPC atlanır, olay doğrudan çalışır.
 *
 * Güvenlik: yalnız `IzinliOlaylar` listesindeki olay adları çağrılır ve hedef,
 * pawn'a `MaksMenzilCm` içinde olmalıdır; istemci keyfi fonksiyon çağıramaz.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "Etkilesim Sunucu"))
class MYPROJECT2_API UEtkilesimSunucu : public UActorComponent
{
	GENERATED_BODY()

public:
	UEtkilesimSunucu();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * "F salon" gibi ipucu pencerelerinin ekranda takılı kalması düzeltmesi: BPC_EtkilesimVurgu her
	 * karakterde kendi ipucu penceresini bu makinenin ekranına ekliyor; diğer oyuncunun karakteri de
	 * (yerelde kopyası olduğundan) senin ekranına ipucu ekleyip hiç silmiyordu. Burada yalnız YEREL
	 * oyuncunun bileşeni çalışır, diğerlerinin bileşeni durdurulur ve pencereleri ekrandan kaldırılır.
	 */
	void VurguYonet();

private:
	FTSTicker::FDelegateHandle VurguTutacagi;
	bool bVurguKaldirildi = false;
	bool VurguTikla(float DeltaTime);

public:
	/** Etkileşim hedefi, kameranın baktığı yönden en fazla bu kadar derece (yarım açı) sapabilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etkilesim", meta = (ClampMin = "5.0", ClampMax = "90.0"))
	float GorusKonisiDerece = 40.f;

	/**
	 * Etkileşim ipucu/kontur için: hedef, YEREL oyuncunun bakış konisi içinde mi? `OlayCagir`'daki sunucu öncesi görüş denetiminin
	 * birebir aynı hesabıdır (gözden bakış yönüne en yakın sınır-kutusu noktası, cos(Derece)), böylece ipucu görünüyorsa Q de çalışır.
	 * Yalnız okuma/hesap: replikasyon yok, RPC yok. BPC_EtkilesimVurgu'da kapı yedek yolunda (en yakın kapı) AND edilir.
	 */
	UFUNCTION(BlueprintPure, Category = "Etkilesim", meta = (WorldContext = "DunyaBaglami", DisplayName = "Etkilesim Gorus Konisinde Mi"))
	static bool EtkilesimGorusKonisindeMi(const UObject* DunyaBaglami, AActor* Hedef, float Derece = 40.f);

	/** Hedef pawn'a bu mesafeden (cm) uzaksa sunucu isteği reddeder. 0 = sınırsız. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etkilesim", meta = (ClampMin = "0.0"))
	float MaksMenzilCm = 800.f;

	/** Sunucuda çalıştırılmasına izin verilen olay (custom event) adları. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etkilesim")
	TArray<FName> IzinliOlaylar;

	/**
	 * Yalnız sunucuda çalışan olaylar (istemcilere yayılmaz). Eşya toplama/bırakma gibi
	 * dünyayı değiştiren işler istemcide yinelenirse kopya nesne doğar.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etkilesim")
	TArray<FName> YalnizSunucuOlaylari;

	/** Kapının `KapiyiKullan` olayını sunucuda çalıştırır; kıza "kapı" olayı bildirir. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Kapiyi Kullan"))
	void KapiyiKullan(AActor* Kapi);

	/** Kapının `OdayiMuhurle` olayını sunucuda çalıştırır; kıza "mühür" olayı bildirir. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Odayi Muhurle"))
	void OdayiMuhurle(AActor* Kapi);

	/** Hedefin `EtkilesimeGec` olayını yalnız sunucuda çalıştırır (anahtar/eşya toplama). */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Esyayi Al"))
	void EsyayiAl(AActor* Esya);

	/** Kasanın `KasayiAc` olayını sunucuda çalıştırır; animasyon/ses herkeste oynar. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Kasayi Ac"))
	void KasayiAc(AActor* Kasa);

	/** Oda görevi nesnesini (AGorevNesnesi) kullanır; iş sunucuda yürür (menzil denetimli). */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Gorev Kullan"))
	void GorevKullan(class AGorevNesnesi* Nesne);

	/** Şifre paneline girilen kodu sunucuya gönderir (Kilit türü). */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Gorev Kod Gir"))
	void GorevKodGir(class AGorevNesnesi* Nesne, const FString& Kod);

	/** Çekmece/dolap kapağı/sandık kapağını (AMobilyaYoneticisi parça indeksi) aç/kapa; iş sunucuda yürür. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Mobilya Degistir"))
	void MobilyaDegistir(int32 Indeks);

	/** Asansör kolunu (0 kabin içi, 1 alt kat çağırma, 2 üst kat çağırma) kullanır; iş sunucuda yürür (menzil denetimli). */
	/** Karakol davası: kanıt al / as, suçla, arabaya bin (30.12). */
	void DavaKullan(class AKarakolDava* Dava, int32 No);

	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Asansor Kullan"))
	void AsansorKullan(class AAsansor* Asansor, int32 KolNo);

	/** Sahibin `AnahtarBirakSunucu` olayını yalnız sunucuda çalıştırır (anahtar bırakma). */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Anahtar Birak Sunucu"))
	void AnahtarBirakSunucuda();

	/**
	 * Envanterdeki adı verilen eşyayı yere fırlatır (istemciden de çağrılır, iş sunucuda yürür).
	 * GucOrani 0..1: basılı tutma süresinin eşdeğeri (envanterden bırakmada sabit, hafif bir atış).
	 * Anahtar `bm_key` olarak, mühür `neckale` (mühür şekli) olarak düşer.
	 */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Esya Birak"))
	void EsyaBirak(const FString& Ad, float GucOrani = 0.15f);

	/**
	 * Envanterden bir sarf eşyasını kullanır (iş sunucuda yürür): Fener Pili → fenerin pilini doldurur, Çakmak Gazı → en boş çakmağı
	 * doldurur (4 yakıt), Panzehir → can +60 ve kısa lanet bağışıklığı. Başarılıysa eşya çantadan bir adet düşer.
	 */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Esya Kullan"))
	void EsyaKullan(const FString& Ad);

	/** "1. Kat Depo mührü" gibi bir ad mühür mü. */
	static bool MuhurAdiMi(const FString& Ad);

	/** Oyuncunun envanter dizisi (`anahtarcantası`); yoksa null. */
	static FArrayProperty* CantaOzelligi(const UObject* Pawn);

	/** Envanterin içeriği (yerel kopya; istemcide ağdan gelen). */
	static TArray<FString> CantaOku(const APawn* Pawn);

	/** Herhangi izinli olayı sunucuda çalıştırır. KizOlayi Yok ise kıza haber verilmez. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Olay Cagir"))
	void OlayCagir(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi);

	/**
	 * Şu an kapı olayını çalıştıran pawn'ı verir (olay sürerken). Blueprint'teki
	 * `Get Player Character(0)` yerine kullanılır; çok oyunculuda sunucuda doğru
	 * oyuncunun envanterine bakılmasını sağlar. Olay dışında oyuncu 0'a düşer.
	 */
	UFUNCTION(BlueprintPure, Category = "Etkilesim", meta = (WorldContext = "DunyaBaglami", DisplayName = "Aktif Etkilesen Pawn"))
	static APawn* AktifEtkilesen(const UObject* DunyaBaglami);

	// --- ÖLÜM / İZLEYİCİ / OYUN SONU (Faz 3) ---

	/**
	 * Yakalanan oyuncunun kendi ekranındaki jumpscare ve kararma bitince çağrılır.
	 * Sunucuda: başka yaşayan oyuncu varsa bu oyuncu izleyici olur, yoksa herkese oyun sonu gider.
	 */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (DisplayName = "Olum Tamamlandi"))
	void OlumTamamlandi();

	/**
	 * Oyuncunun toplam can sayısı. İlk can gidince jumpscare + kararmadan sonra aynı yerde yeniden doğar
	 * (kız uzağa ışınlanır); son can gidince tam ölür: başkası hayattaysa onun gözünden izler, yoksa oyun biter.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etkilesim|Can", meta = (ClampMin = "1"))
	int32 BaslangicCan = 2;

	/** Tüm oyunculara (kendi ekranlarında) oyun sonu ekranını gösterir. Yalnız sunucuda çağrılır. */
	UFUNCTION(BlueprintCallable, Category = "Etkilesim", meta = (WorldContext = "DunyaBaglami", DisplayName = "Herkese Oyun Sonu"))
	static void HerkeseOyunSonu(const UObject* DunyaBaglami, EOyunSonuTuru Tur, const FString& Sebep);

	/** Ölü işaretli olmayan oyuncu pawn'ları. */
	static TArray<APawn*> YasayanOyuncular(const UObject* DunyaBaglami);

	/** Sunucu: oyuncu son canını da yitirdi (izleyici). Kız haritada olmasa da geçerlidir. */
	bool OlduMu() const { return bOldu; }

	/** Askılık işini el animasyonuyla yapar: istek hareketin temas anında gider. Anahtarsız alma gibi reddedilecek iş hemen sorulur. */
	void AskilikAnimli(AActor* Kapi, uint8 Islem, USceneComponent* Hedef, const FVector& HedefYerel);

	/** Kapı askılığı: 1 as, 2 yak, 3 al. İş sunucuda yürür (LanetSistemi.cpp: LanetAskilikSunucu). */
	void AskilikKullan(AActor* Kapi, uint8 Islem);

	/** Sunucudan sahibin ekranına kısa lanet mesajı. */
	UFUNCTION(Client, Reliable)
	void ClientLanetMesaji(const FString& Mesaj, FColor Renk);

	/** Dolaba saklanma: istemci girişini/çıkışını sunucuya bildirir (konum: kapsülün gideceği yer). */
	UFUNCTION(Server, Reliable)
	void ServerSaklan(bool bGir, FVector Konum);

protected:
public:
	/** Salıncak: 1 = otur, 2 = kalk, 3 = hız ver (DisMekanYonetici). */
	UFUNCTION(Server, Reliable)
	void ServerSalincak(uint8 Komut);

protected:
	UFUNCTION(Server, Reliable)
	void ServerOlumTamamlandi();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastEsyaSesi(FVector Konum);

	/** Kilitli/mühürlü kapı denendiğinde: kapı kolu tıkırtısı (herkes kendi makinesinde duyar). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastKilitliSes(FVector Konum);

	UFUNCTION(Client, Reliable)
	void ClientIzleyiciOl();

	/** Ölen oyuncunun kendi ekranında: jumpscare artıklarını temizle, kamerayı/girdiyi geri ver, kalan canı göster. */
	UFUNCTION(Client, Reliable)
	void ClientYenidenDog(int32 Kalan, FVector Konum, FRotator Yon);

	UFUNCTION(Server, Reliable)
	void ServerAskilik(AActor* Kapi, uint8 Islem);

	/** Odanın bütün kapılarındaki mührü her makinede kaldırır (sunucu karar verdikten sonra). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastMuhurCoz(const FString& MuhurAdi);

	UFUNCTION(Client, Reliable)
	void ClientOyunSonu(EOyunSonuTuru Tur, const FString& Sebep);

	UFUNCTION(Server, Reliable)
	void ServerEsyaBirak(const FString& Ad, float GucOrani);

	UFUNCTION(Server, Reliable)
	void ServerEsyaKullan(const FString& Ad);

	/** Sahibe kullanma sonucu: ekranda kısa mesaj + (başarılıysa) kısa ekran efekti. Tur: 2 gaz, 3 pil, 4 panzehir. */
	UFUNCTION(Client, Reliable)
	void ClientKullanSonucu(int32 Tur, bool bBasarili, const FString& Mesaj);

	UFUNCTION(Server, Reliable)
	void ServerMobilyaDegistir(int32 Indeks);

	UFUNCTION(Server, Reliable)
	void ServerDavaKullan(class AKarakolDava* Dava, int32 No);

	UFUNCTION(Server, Reliable)
	void ServerAsansorKullan(class AAsansor* Asansor, int32 KolNo);

	UFUNCTION(Server, Reliable)
	void ServerGorevKullan(class AGorevNesnesi* Nesne);

	UFUNCTION(Server, Reliable)
	void ServerGorevKodGir(class AGorevNesnesi* Nesne, const FString& Kod);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerOlayCagir(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOlayCagir(AActor* Hedef, FName OlayAdi, int32 HedefAcik);

private:
	/** Sunucu: oyuncu oyundan çıktı/koptu — anahtarlarını yere bırakır, ölü kimliğini kaydeder, izleyenleri yönlendirir. */
	void AyrilanOyuncuTemizligi();
	/** Sunucu: pawn'ın anahtarlarını kilitli/mühürlü olmayan rastgele noktalara dağıtır. */
	void EnvanteriDagit();
	/** Sunucu: yeni giren oyuncu daha önce ölüp çıkmışsa izleyici olarak başlatır. */
	void GelenOyuncuKontrolu();
	FString KimlikOku() const;

	FString KimlikMetni;
	FTimerHandle GelenKontrolZamanlayici;

	/** Sunucu: kalan can (-1 = henüz hiç ölmedi, BaslangicCan ile başlar). */
	int32 KalanCan = -1;

	/** Sunucu: son can da gitti. */
	bool bOldu = false;

	/** Sunucu: oyuncunun oyunda ilk doğduğu konum/yön (can yitirince buraya döner). */
	FVector IlkDogusKonum = FVector::ZeroVector;
	FRotator IlkDogusYon = FRotator::ZeroRotator;
	bool bIlkDogusKayitli = false;

	/** Sunucu: ilk can gitti — oyuncuyu aynı yerde canlandırır, kızı uzağa alır. */
	void YenidenDog(int32 Kalan);

	void SunucudaYurut(AActor* Hedef, FName OlayAdi, EKizOlay KizOlayi);
	bool YerelCagir(AActor* Hedef, FName OlayAdi) const;

	/** Sunucu: adı verilen eşyayı dizinin başına alıp bırakma olayını yürütür. */
	void EsyaBirakSunucuda(const FString& Ad, float GucOrani);

	/** Sunucu: dizideki İLK eşya mühürse onu `neckale` olarak doğurup fırlatır (anahtar şekli yerine). */
	void MuhurFirlat(APawn* Pawn);

	/** Envanter dağıtılırken (ölüm/çıkış) mühür fırlatma itkisiz doğar; konumu sonra taşınır. */
	bool bDagitiyor = false;

	/** Olay çalışırken etkileşen pawn (iç içe çağrıya karşı eskisi geri yüklenir). */
	static TWeakObjectPtr<APawn> AktifPawn;
};

