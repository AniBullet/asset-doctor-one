// Copyright (c) 2026 Bullet.S. MIT License.

// The Fab gallery pictures: the panel in a window of its own, drawn offscreen and read back pixel for pixel (no screen,
// no mouse). Runs only when asked: `.\Dev.ps1 gallery` creates the sample folder (Tools/gallery_content.py), runs this
// with -GalleryDir=<dir> -RenderOffscreen, then lays the pictures out at 1920x1080 (Tools/make_gallery.py).

#include "CoreMinimal.h"
#include "AssetDoctorProfileStore.h"
#include "Core/NamingTable.h"
#include "Core/ProfileEdit.h"
#include "Core/Standards.h"
#include "SAssetDoctorPanel.h"
#include "SAssetDoctorRulesPage.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Presses Fix and opens the pages the way their buttons do. A friend of the panel and the rules page. */
struct FAssetDoctorGalleryAccess
{
	static void Fix(SAssetDoctorPanel& Panel) { Panel.OnFix(); }
	static TSharedPtr<SAssetDoctorRulesPage> Rules(SAssetDoctorPanel& Panel)
	{
		Panel.ShowPage(EAssetDoctorPage::Rules);
		return Panel.RulesPage;
	}
	/** Naming with its own prefix table (Epic's to start from). */
	static void CustomTable(SAssetDoctorRulesPage& Page)
	{
		Page.Edit([](AssetDoctor::FProfile& Profile)
		{
			for (AssetDoctor::FEntry& Entry : Profile.Entries)
			{
				if (Entry.Standard != "Naming" || !Entry.Folders.empty() || !Entry.AssetClasses.empty())
				{
					continue;
				}
				for (const AssetDoctor::FStandard& Standard : AssetDoctor::GetStandards())
				{
					for (const AssetDoctor::FParam& Param : Standard.Params)
					{
						if (std::string(Standard.Id) == "Naming" && std::string(Param.Id) == "scheme")
						{
							AssetDoctor::ChooseCustom(Entry, Param, AssetDoctor::SchemeNameRows("Epic"));
						}
					}
				}
			}
		});
	}
	/** After the page was rebuilt for the standard: a new selection folds the table. */
	static void OpenTable(SAssetDoctorRulesPage& Page)
	{
		Page.bNameTableOpen = true;
		Page.RequestRebuild();
	}
};

namespace GalleryLocal
{
	struct FStep
	{
		FString Name;
		TFunction<void()> Do;
		int32 Frames;
	};

	/** One step, then frames and at least half a second for the scan, the list and the fix to settle and draw. */
	class FRunSteps : public IAutomationLatentCommand
	{
	public:
		explicit FRunSteps(TArray<FStep>&& InSteps) : Steps(MoveTemp(InSteps)) {}

		virtual bool Update() override
		{
			if (Wait > 0 || FPlatformTime::Seconds() < Until)
			{
				--Wait;
				return false;
			}
			if (Next >= Steps.Num())
			{
				return true;
			}
			Steps[Next].Do();
			Wait = Steps[Next].Frames;
			Until = FPlatformTime::Seconds() + 0.5;
			++Next;
			return false;
		}

	private:
		TArray<FStep> Steps;
		int32 Next = 0;
		int32 Wait = 0;
		double Until = 0.0;
	};

	struct FGallery
	{
		FAutomationTestBase& Test;
		FString Dir;
		TSharedPtr<SWindow> Window;
		TSharedPtr<SAssetDoctorPanel> Panel;
		TSharedPtr<SAssetDoctorRulesPage> Rules;

		FGallery(FAutomationTestBase& InTest, const FString& InDir) : Test(InTest), Dir(InDir) {}

		void Open()
		{
			Panel = SNew(SAssetDoctorPanel);
			// Drawn at 1.5x (see RunTest), placed 1:1 under a one-line title on a 1920x1080 card: no resampling, so the
			// text stays sharp, and large enough to read where Fab shows the picture smaller.
			Window = SNew(SWindow)
				.Title(FText::FromString(TEXT("Asset Doctor")))
				.ScreenPosition(FVector2D(40, 40))
				.ClientSize(FVector2D(1794, 860)) // with the border and title bar: 1800x900, the frame on the card
				.AutoCenter(EAutoCenter::None)
				.SizingRule(ESizingRule::UserSized)
				[
					SNew(SBorder).Padding(0.f).BorderImage(FAppStyle::GetBrush("Brushes.Panel"))[ Panel.ToSharedRef() ]
				];
			FSlateApplication::Get().AddWindow(Window.ToSharedRef(), true);
		}

		void Shot(const FString& Name)
		{
			FIntVector Size(0, 0, 0);
			TArray<FColor> Data;
			if (!Window.IsValid() || !FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Data, Size) || Data.Num() == 0)
			{
				Test.AddError(FString::Printf(TEXT("[gallery] could not read the pixels of %s"), *Name));
				return;
			}
			for (FColor& Pixel : Data)
			{
				Pixel.A = 255;
			}
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Data.GetData(), Data.Num()), Png);
			const FString Path = Dir / (Name + TEXT(".png"));
			FFileHelper::SaveArrayToFile(Png, *Path);
			Test.AddInfo(FString::Printf(TEXT("[gallery] wrote %s (%dx%d)"), *Path, Size.X, Size.Y));
		}

		void Close()
		{
			FSlateApplication::Get().DismissAllMenus();
			if (Window.IsValid())
			{
				Window->RequestDestroyWindow();
			}
			Window.Reset();
			Rules.Reset();
			Panel.Reset();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAssetDoctorGalleryTest, "AssetDoctorOne.Gallery", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAssetDoctorGalleryTest::RunTest(const FString& Parameters)
{
	using namespace GalleryLocal;
	FString Dir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("GalleryDir="), Dir) || !FSlateApplication::IsInitialized() || GUsingNullRHI
		|| !FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")))
	{
		AddInfo(TEXT("[gallery] skipped: run .\\Dev.ps1 gallery"));
		return true;
	}
	IFileManager::Get().MakeDirectory(*Dir, true);

	// English pictures for the store; the project's profile and the language come back afterwards.
	const FString File = FAssetDoctorProfileStore::GetProfilePath();
	FString Saved;
	const bool bHadFile = FFileHelper::LoadFileToString(Saved, *File);
	const FString Language = FInternationalization::Get().GetCurrentLanguage()->GetName();
	IFileManager::Get().Delete(*File, false, true, true);
	FInternationalization::Get().SetCurrentLanguage(TEXT("en"));
	const float Scale = FSlateApplication::Get().GetApplicationScale();
	FSlateApplication::Get().SetApplicationScale(1.5f);

	const TSharedRef<FGallery> G = MakeShared<FGallery>(*this, Dir);
	TArray<FStep> Steps;
	Steps.Add({ TEXT("scan"), [G]()
	{
		G->Open();
		G->Panel->Scan({ TEXT("/Game/Demo") }, {});
	}, 20 });
	Steps.Add({ TEXT("results"), [G]() { G->Shot(TEXT("results")); }, 2 });
	Steps.Add({ TEXT("fix"), [G]() { FAssetDoctorGalleryAccess::Fix(*G->Panel); }, 30 });
	Steps.Add({ TEXT("fixed"), [G]() { G->Shot(TEXT("fixed")); }, 2 });
	Steps.Add({ TEXT("rules"), [this, G]()
	{
		G->Rules = FAssetDoctorGalleryAccess::Rules(*G->Panel);
		if (!G->Rules.IsValid())
		{
			AddError(TEXT("[gallery] no rules page"));
			return;
		}
		G->Rules->SelectStandard(TEXT("Texture"));
	}, 10 });
	Steps.Add({ TEXT("rules shot"), [G]() { G->Shot(TEXT("rules")); }, 2 });
	Steps.Add({ TEXT("naming"), [G]()
	{
		if (G->Rules.IsValid())
		{
			G->Rules->SelectStandard(TEXT("Naming"));
			FAssetDoctorGalleryAccess::CustomTable(*G->Rules);
		}
	}, 10 });
	Steps.Add({ TEXT("naming table"), [G]()
	{
		if (G->Rules.IsValid())
		{
			FAssetDoctorGalleryAccess::OpenTable(*G->Rules);
		}
	}, 10 });
	Steps.Add({ TEXT("naming shot"), [G]() { G->Shot(TEXT("naming")); }, 2 });
	Steps.Add({ TEXT("restore"), [this, G, File, Saved, bHadFile, Language, Scale]()
	{
		G->Close();
		FSlateApplication::Get().SetApplicationScale(Scale);
		FInternationalization::Get().SetCurrentLanguage(Language);
		IFileManager::Get().Delete(*File, false, true, true);
		if (bHadFile)
		{
			FFileHelper::SaveStringToFile(Saved, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}
		AddInfo(TEXT("[gallery] done"));
	}, 0 });
	ADD_LATENT_AUTOMATION_COMMAND(FRunSteps(MoveTemp(Steps)));
	return true;
}

#endif
