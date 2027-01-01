#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Containers/Ticker.h"
#include "GirisSekansi.generated.h"

class ACameraActor;
class SGirisEkrani;
class UAudioComponent;
class UPointLightComponent;
class UTexture2D;
class UUserWidget;
class FGirisGirdiIsleyici;

/**
 * Yeni oyunun açılış sekansı (18.11): hikâye + oynanışı anlatan, atlanabilir fragman tarzı giriş.
 *
 *  1) Siyah ekranda yer/yıl ve hikâye cümleleri (daktilo/film jenerik düzeni),
 *  2) Gerçek evin içinden 3 sinematik çekim (letterbox, yavaş ilerleme, altyazı): hol, tapınak, doğu koridoru,
 *  3) Başlık kartı (MAHZEN) + kapı vuruşu,
 *  4) "Nasıl oynanır" kartı: tuşlar ayarlardan okunur (kullanıcı değiştirdiyse doğru harf görünür),
 *  5) Oyuna geçiş + birkaç saniye "Hedef" satırı.
 *
 * Yalnızca Ana Menü -> YENİ OYUN / CO-OP KUR ile açılan oyunda bir kez oynar (UMahzenArayuz::OyunuBaslat bayrağı kurar).
 * "Devam Et" ve "Tekrar Dene" göstermez. Herhangi bir tuş / fare tıklaması atlar. `mahzen.GirisAtla 1` kapatır.
 *
 * Dünya zorluk ekranı yüzünden donuk olabileceği için (time dilation 1e-4) her şey çekirdek ticker ile gerçek zamanda sürülür;
 * kamera hareketini kendi ticker'ımız yapar, oyun HUD'ı sekans boyunca gizlenir.
 */
UCLASS()
class MYPROJECT2_API UGirisSekansi : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Bir sonraki açılan oyun dünyasında sekans gösterilsin (UMahzenArayuz::OyunuBaslat çağırır). */
	static void SonrakiOyundaGoster();

	/** Sekans şu an oynuyor mu (gerilim sesi / saklanma ipuçları bu sürede kapalı kalır). */
	bool SekansAktifMi() const { return bBasladi && !bBitti; }

private:
	bool Guncelle(float DeltaTime);
	void Baslat(APlayerController* PC);
	void Bitir();
	void KamerayiSur(float T);
	void HudGizle(bool bYeniTara);
	void HudGeri();
	void SesCal(const TCHAR* Yol, float Ses);

	FTSTicker::FDelegateHandle TickerTutamaci;
	TSharedPtr<SGirisEkrani> Ekran;
	TSharedPtr<FGirisGirdiIsleyici> Girdi;
	TWeakObjectPtr<ACameraActor> Kamera;
	TWeakObjectPtr<APlayerController> Denetleyici;
	TWeakObjectPtr<UAudioComponent> Uguldu;
	TWeakObjectPtr<UAudioComponent> Nabiz;
	TWeakObjectPtr<UPointLightComponent> Isik;

	// Sekansta kullanılan oyun içi varlıklar (GC tutması için UPROPERTY)
	UPROPERTY() TObjectPtr<UTexture2D> TexMahzen;
	UPROPERTY() TObjectPtr<UTexture2D> TexRitual;
	UPROPERTY() TObjectPtr<UTexture2D> TexNotRitual;
	UPROPERTY() TObjectPtr<UTexture2D> TexNotEv;
	UPROPERTY() TObjectPtr<UTexture2D> TexKagit;
	UPROPERTY() TObjectPtr<UObject> FontDaktilo;
	UPROPERTY() TObjectPtr<UObject> FontEl;

	int32 SayiOda = 0;
	int32 SayiKasa = 0;
	int32 SayiAnahtar = 0;
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> Gizlenen;

	double BaslamaZamani = 0.0;
	double SonHudTarama = 0.0;
	float Sure = 0.f;
	float AtlaZamani = -1.f;     // atlandıysa atlanma anı
	bool bBasladi = false;
	bool bGirdiKapali = false;
	bool bBitti = false;
	int32 SonOlayIndeksi = -1;
};
