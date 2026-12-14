// Copyright (c) 2026 Bullet.S. MIT License.
// The rules page in a real editor window, driven with real input: mouse moves, clicks, typing and keys go through
// FSlateApplication the way the operating system's would, menus open as their own windows, and the pictures are the
// window as the editor draws it. This covers what the offscreen screenshot test (AssetDoctorUiShotTests.cpp) cannot:
// hover, the tick of a check box, menus opened by a click, the folder and type pickers, focus while typing, the red box.
//
// Runs only with -RenderOffscreen (`.\Dev.ps1 shot`): the windows are then virtual and nothing reaches the screen,
// the mouse or the keyboard of whoever sits at the computer. Pictures go to <UiShotDir>/live_*.png.

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "AssetDoctorProfileStore.h"
#include "SAssetDoctorRulesPage.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "ContentBrowserModule.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace UiLiveLocal
{
	const FName TextBlockType(TEXT("STextBlock"));
	const FName ButtonType(TEXT("SButton"));
	const FName ComboType(TEXT("SComboButton"));
	const FName TextBoxType(TEXT("SEditableTextBox"));
	const FName SearchBoxType(TEXT("SSearchBox"));

	void Collect(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SWidget>>& Out)
	{
		Out.Add(Widget);
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
			if (Child->GetVisibility().IsVisible())
			{
				Collect(Child, Out);
			}
		}
	}

	TSharedPtr<SWidget> Ancestor(const TSharedRef<SWidget>& Widget, const TArray<FName>& Types)
	{
		for (TSharedPtr<SWidget> Parent = Widget->GetParentWidget(); Parent.IsValid(); Parent = Parent->GetParentWidget())
		{
			if (Types.Contains(Parent->GetType()))
			{
				return Parent;
			}
		}
		return nullptr;
	}

	TSharedPtr<SWidget> FirstOfType(const TSharedRef<SWidget>& Root, FName Type)
	{
		TArray<TSharedRef<SWidget>> All;
		Collect(Root, All);
		for (const TSharedRef<SWidget>& Each : All)
		{
			if (Each->GetType() == Type)
			{
				return Each;
			}
		}
		return nullptr;
	}

	/**
	 * One step of the flow, then a few frames for Slate to lay out, draw and settle before the next, and at least
	 * MinSeconds: offscreen frames are fast, and a search box reports its text only after a short pause in typing.
	 */
	struct FStep
	{
		FString Name;
		TFunction<void()> Do;
		int32 Frames;
	};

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
			Until = FPlatformTime::Seconds() + MinSeconds;
			++Next;
			return false;
		}

	private:
		TArray<FStep> Steps;
		int32 Next = 0;
		int32 Wait = 0;
		double Until = 0.0;
		static constexpr double MinSeconds = 0.4;
	};

	/** The window, the page and the input that drives them. */
	class FLive
	{
	public:
		FLive(FAutomationTestBase& InTest, const FString& InDir) : Test(InTest), Dir(InDir) {}

		void Open(FVector2D Size)
		{
			// An editor on screen has the Content Browser loaded long before anyone opens this page; this one, started
			// for the tests, has not, and loading it while the folder picker opens closes that menu again.
			FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
			Page = SNew(SAssetDoctorRulesPage);
			Window = SNew(SWindow)
				.Title(FText::FromString(TEXT("Asset Doctor live test")))
				.ScreenPosition(FVector2D(40, 40))
				.ClientSize(Size)
				.AutoCenter(EAutoCenter::None)
				.SizingRule(ESizingRule::UserSized)
				[
					SNew(SBorder).Padding(0.f).BorderImage(FAppStyle::GetBrush("Brushes.Panel"))[ Page.ToSharedRef() ]
				];
			FSlateApplication::Get().AddWindow(Window.ToSharedRef(), true);
		}

		void Close()
		{
			if (Window.IsValid())
			{
				FSlateApplication::Get().DismissAllMenus();
				Window->RequestDestroyWindow();
				Window.Reset();
			}
			Page.Reset();
		}

		/** Our window and the menus it opened. */
		TArray<TSharedRef<SWindow>> Windows() const
		{
			TArray<TSharedRef<SWindow>> Out;
			if (Window.IsValid())
			{
				Out.Add(Window.ToSharedRef());
				for (int32 Index = 0; Index < Out.Num(); ++Index)
				{
					Out.Append(Out[Index]->GetChildWindows());
				}
			}
			return Out;
		}

		void LogWindows(const TCHAR* When) const
		{
			for (const TSharedRef<SWindow>& Each : Windows())
			{
				const FVector2D Position = Each->GetPositionInScreen();
				const FVector2D Size = Each->GetSizeInScreen();
				Test.AddInfo(FString::Printf(TEXT("[uilive] window %s: %.0f,%.0f %.0fx%.0f%s"), When, Position.X, Position.Y, Size.X, Size.Y,
					Each->IsVisible() ? TEXT("") : TEXT(" (hidden)")));
			}
		}

		/** The newest menu or picker; the error bubble of a value box is a window too, and is not one. */
		TSharedPtr<SWindow> Menu() const
		{
			const TArray<TSharedRef<SWindow>> All = Windows();
			for (int32 Index = All.Num() - 1; Index > 0; --Index)
			{
				// The bubble is a one-line window holding an error text; a picker can hold one too, but is taller.
				const bool bBubble = All[Index]->GetSizeInScreen().Y < 60.f && FirstOfType(All[Index], FName(TEXT("SErrorText"))).IsValid();
				if (!bBubble)
				{
					return All[Index];
				}
			}
			return nullptr;
		}

		TArray<TSharedRef<SWidget>> Texts(const TSharedRef<SWidget>& Root, const FString& Text) const
		{
			TArray<TSharedRef<SWidget>> All;
			Collect(Root, All);
			TArray<TSharedRef<SWidget>> Found;
			for (const TSharedRef<SWidget>& Each : All)
			{
				if (Each->GetType() == TextBlockType && StaticCastSharedRef<STextBlock>(Each)->GetText().ToString() == Text)
				{
					Found.Add(Each);
				}
			}
			return Found;
		}

		/** The first text Text in Root, or a test error naming What. */
		TSharedPtr<SWidget> Find(const TSharedPtr<SWidget>& Root, const FString& Text, const TCHAR* What)
		{
			const TArray<TSharedRef<SWidget>> Found = Root.IsValid() ? Texts(Root.ToSharedRef(), Text) : TArray<TSharedRef<SWidget>>();
			if (Found.Num() == 0)
			{
				Test.AddError(FString::Printf(TEXT("[uilive] %s: no \"%s\""), What, *Text));
				return nullptr;
			}
			return Found[0];
		}

		/** The nearest widget around a label that holds a control of Type: a parameter line or a rule line. */
		TSharedPtr<SWidget> LineOf(const FString& Label, FName Type)
		{
			const TSharedPtr<SWidget> Found = Find(Page, Label, TEXT("line"));
			for (TSharedPtr<SWidget> Parent = Found.IsValid() ? Found->GetParentWidget() : nullptr; Parent.IsValid(); Parent = Parent->GetParentWidget())
			{
				if (const TSharedPtr<SWidget> Control = FirstOfType(Parent.ToSharedRef(), Type))
				{
					return Control;
				}
			}
			Test.AddError(FString::Printf(TEXT("[uilive] no control next to \"%s\""), *Label));
			return nullptr;
		}

		static FVector2D Center(const TSharedRef<SWidget>& Widget)
		{
			const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
			return FVector2D(Geometry.LocalToAbsolute(Geometry.GetLocalSize() * 0.5f));
		}

		void MoveTo(const FVector2D& Position)
		{
			FSlateApplication::Get().SetCursorPos(Position);
			const TSet<FKey> None;
			FSlateApplication::Get().ProcessMouseMoveEvent(FPointerEvent(0, Position, Mouse, None, EKeys::Invalid, 0.f, FModifierKeysState()));
			Mouse = Position;
		}

		/** A left click at the middle of Widget: move, press, release, as the mouse does. */
		void Click(const TSharedPtr<SWidget>& Widget, const TCHAR* What)
		{
			if (!Widget.IsValid())
			{
				Test.AddError(FString::Printf(TEXT("[uilive] nothing to click for %s"), What));
				return;
			}
			const FVector2D Position = Center(Widget.ToSharedRef());
			MoveTo(Position);
			const TSet<FKey> Down = { EKeys::LeftMouseButton };
			const TSet<FKey> Up;
			FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Position, Position, Down, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
			FSlateApplication::Get().ProcessMouseButtonUpEvent(FPointerEvent(0, Position, Position, Up, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
			Test.AddInfo(FString::Printf(TEXT("[uilive] clicked %s at %.0f,%.0f"), What, Position.X, Position.Y));
		}

		/** Clicks the button (or dropdown) that holds the text Label inside Root. */
		void ClickText(const TSharedPtr<SWidget>& Root, const FString& Label)
		{
			const TSharedPtr<SWidget> Found = Find(Root, Label, TEXT("click"));
			const TSharedPtr<SWidget> Button = Found.IsValid() ? Ancestor(Found.ToSharedRef(), { ButtonType, ComboType, FName(TEXT("SMenuEntryButton")) }) : nullptr;
			Click(Button.IsValid() ? Button : Found, *Label);
		}

		void Type(const FString& Text)
		{
			for (const TCHAR Char : Text)
			{
				FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(Char, FModifierKeysState(), 0, false));
			}
		}

		void Key(const FKey& Key, bool bControl = false)
		{
			const FModifierKeysState Modifiers(false, false, bControl, false, false, false, false, false, false);
			FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, Modifiers, 0, false, 0, 0));
			FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, Modifiers, 0, false, 0, 0));
		}

		/** Widget as the editor draws it now; empty when it could not be read. */
		TArray<FColor> Pixels(const TSharedRef<SWidget>& Widget, FIntVector& OutSize)
		{
			TArray<FColor> Out;
			if (!FSlateApplication::Get().TakeScreenshot(Widget, Out, OutSize))
			{
				Out.Reset();
			}
			return Out;
		}

		void Shot(const FString& Name, const TSharedPtr<SWidget>& Widget = nullptr)
		{
			const TSharedPtr<SWidget> Target = Widget.IsValid() ? Widget : TSharedPtr<SWidget>(Window);
			FIntVector Size(0, 0, 0);
			TArray<FColor> Data = Target.IsValid() ? Pixels(Target.ToSharedRef(), Size) : TArray<FColor>();
			if (Data.Num() == 0)
			{
				Test.AddError(FString::Printf(TEXT("[uilive] could not read the pixels of %s"), *Name));
				return;
			}
			for (FColor& Pixel : Data)
			{
				Pixel.A = 255;
			}
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Data.GetData(), Data.Num()), Png);
			const FString Path = Dir / FString::Printf(TEXT("live_%s.png"), *Name);
			FFileHelper::SaveArrayToFile(Png, *Path);
			Test.AddInfo(FString::Printf(TEXT("[uilive] wrote %s"), *Path));
		}

		/** The colour of one pixel of Widget as drawn, at a fraction of its size. */
		FColor PixelAt(const TSharedRef<SWidget>& Widget, FVector2D Fraction)
		{
			FIntVector Size(0, 0, 0);
			const TArray<FColor> Data = Pixels(Widget, Size);
			if (Data.Num() == 0)
			{
				return FColor::Transparent;
			}
			const int32 X = FMath::Clamp(int32(Size.X * Fraction.X), 0, Size.X - 1);
			const int32 Y = FMath::Clamp(int32(Size.Y * Fraction.Y), 0, Size.Y - 1);
			return Data[Y * Size.X + X];
		}

		bool FocusIsIn(const TSharedPtr<SWidget>& Widget) const
		{
			for (TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetKeyboardFocusedWidget(); Focused.IsValid(); Focused = Focused->GetParentWidget())
			{
				if (Focused == Widget)
				{
					return true;
				}
			}
			return false;
		}

		FString ProfileText() const
		{
			FString Text;
			FFileHelper::LoadFileToString(Text, *FAssetDoctorProfileStore::GetProfilePath());
			return Text;
		}

		FAutomationTestBase& Test;
		FString Dir;
		TSharedPtr<SWindow> Window;
		TSharedPtr<SAssetDoctorRulesPage> Page;
		FVector2D Mouse = FVector2D::ZeroVector;
		FString Before;
		TSharedPtr<SEditableTextBox> ValueBox;
		TSharedPtr<SWidget> NavRow;
		FColor NavIdle;
	};

	TArray<FStep> MakeFlow(FAutomationTestBase& Test, const TSharedRef<FLive>& L)
	{
		TArray<FStep> Steps;
		auto Add = [&Steps](const TCHAR* Name, TFunction<void()> Do, int32 Frames = 4) { Steps.Add({ Name, MoveTemp(Do), Frames }); };

		Add(TEXT("open"), [L]()
		{
			L->Open(FVector2D(1000, 700));
			L->Page->SelectStandard(TEXT("Texture"));
		}, 8);

		// A switched-on rule shows a tick: blue strokes on the dark box, not an empty box and not a filled block.
		Add(TEXT("check box"), [&Test, L]()
		{
			L->Shot(TEXT("01_texture"));
			const TSharedPtr<SWidget> Title = L->Find(L->Page, TEXT("尺寸过大"), TEXT("rule"));
			const TSharedPtr<SWidget> Box = Title.IsValid() ? Ancestor(Title.ToSharedRef(), { FName(TEXT("SCheckBox")) }) : nullptr;
			if (!Box.IsValid())
			{
				Test.AddError(TEXT("[uilive] no check box around the rule"));
				return;
			}
			// The box is the left part of the check box widget, a square as high as it.
			const TSharedPtr<SWidget> Image = FirstOfType(Box.ToSharedRef(), FName(TEXT("SImage")));
			FIntVector Size(0, 0, 0);
			const TArray<FColor> Data = L->Pixels(Image.IsValid() ? Image.ToSharedRef() : Box.ToSharedRef(), Size);
			int32 Blue = 0;
			for (const FColor& Pixel : Data)
			{
				Blue += Pixel.B > 150 && Pixel.R < 80;
			}
			Test.AddInfo(FString::Printf(TEXT("[uilive] check box %dx%d: %d blue pixels"), Size.X, Size.Y, Blue));
			const int32 Area = FMath::Max(1, Size.X * Size.Y);
			Test.TestTrue(TEXT("[uilive] a ticked rule shows a tick"), Blue > Area / 20 && Blue < Area / 2);
		});

		// Hover lights up a row of the left list.
		Add(TEXT("hover: before"), [&Test, L]()
		{
			const TSharedPtr<SWidget> Label = L->Find(L->Page, TEXT("文件夹"), TEXT("left list"));
			L->NavRow = Label.IsValid() ? Ancestor(Label.ToSharedRef(), { ButtonType }) : nullptr;
			if (L->NavRow.IsValid())
			{
				L->NavIdle = L->PixelAt(L->NavRow.ToSharedRef(), FVector2D(0.5, 0.1));
				L->MoveTo(L->Center(L->NavRow.ToSharedRef()));
			}
		});
		Add(TEXT("hover: after"), [&Test, L]()
		{
			if (!L->NavRow.IsValid())
			{
				Test.AddError(TEXT("[uilive] no row for Folders in the left list"));
				return;
			}
			const FColor Hovered = L->PixelAt(L->NavRow.ToSharedRef(), FVector2D(0.5, 0.1));
			Test.AddInfo(FString::Printf(TEXT("[uilive] left row %02X%02X%02X, hovered %02X%02X%02X"), L->NavIdle.R, L->NavIdle.G, L->NavIdle.B, Hovered.R, Hovered.G, Hovered.B));
			Test.TestTrue(TEXT("[uilive] hovering a row of the left list lights it up"), Hovered.R > L->NavIdle.R);
			L->Shot(TEXT("02_hover"));
			L->MoveTo(FVector2D(900, 600));
		});

		// A severity picked from the menu its dropdown opens: the menu shows, the pick is saved at once, the menu closes.
		Add(TEXT("severity: open"), [L]() { L->Click(L->LineOf(TEXT("尺寸过大"), ComboType), TEXT("severity of Too large")); });
		Add(TEXT("severity: pick"), [&Test, L]()
		{
			const TSharedPtr<SWindow> Menu = L->Menu();
			Test.TestTrue(TEXT("[uilive] the severity dropdown opens a menu"), Menu.IsValid());
			if (Menu.IsValid())
			{
				L->Shot(TEXT("03_severity_menu"), Menu);
				L->ClickText(Menu, TEXT("错误"));
			}
		});
		Add(TEXT("severity: saved"), [&Test, L]()
		{
			Test.TestFalse(TEXT("[uilive] the menu closes after the pick"), L->Menu().IsValid());
			Test.TestTrue(TEXT("[uilive] the pick is saved to the profile"), L->ProfileText().Contains(TEXT("\"Texture.TooBig\": \"error\"")));
		});

		// A custom value: typed in, wrong, Enter. The box stays red and the file keeps the old value.
		Add(TEXT("custom: open"), [L]() { L->Click(L->LineOf(TEXT("最大尺寸"), ComboType), TEXT("largest size")); });
		Add(TEXT("custom: pick"), [L]()
		{
			if (const TSharedPtr<SWindow> Menu = L->Menu())
			{
				L->ClickText(Menu, TEXT("自定义…"));
			}
		});
		Add(TEXT("custom: type"), [L]()
		{
			L->ValueBox = StaticCastSharedPtr<SEditableTextBox>(L->LineOf(TEXT("最大尺寸"), TextBoxType));
			L->Before = L->ProfileText();
			L->Click(L->ValueBox, TEXT("custom value box"));
			L->Key(EKeys::A, true);
			L->Type(TEXT("12x"));
			L->Key(EKeys::Enter);
		});
		Add(TEXT("custom: red"), [&Test, L]()
		{
			L->Shot(TEXT("04_wrong_value"));
			if (L->ValueBox.IsValid())
			{
				Test.TestEqual(TEXT("[uilive] the typed value is in the box"), L->ValueBox->GetText().ToString(), FString(TEXT("12x")));
				Test.TestTrue(TEXT("[uilive] a wrong value stays red after Enter"), L->ValueBox->HasError());
			}
			Test.TestEqual(TEXT("[uilive] a wrong value is not saved"), L->ProfileText(), L->Before);
			// Then a right one: the red goes and the value is saved.
			L->Click(L->ValueBox, TEXT("custom value box"));
			L->Key(EKeys::A, true);
			L->Type(TEXT("3000"));
			L->Key(EKeys::Enter);
		});
		Add(TEXT("custom: fixed"), [&Test, L]()
		{
			if (L->ValueBox.IsValid())
			{
				Test.TestFalse(TEXT("[uilive] a corrected value is no longer red"), L->ValueBox->HasError());
			}
			Test.TestTrue(TEXT("[uilive] a corrected value is saved"), L->ProfileText().Contains(TEXT("3000")));
			Test.TestEqual(TEXT("[uilive] no window is left open after a corrected value"), L->Windows().Num(), 1);
			L->LogWindows(TEXT("after the corrected value"));
		});

		// An override: a folder from the content browser's picker, a type from the class picker, then Add.
		Add(TEXT("override: strip"), [L]() { L->ClickText(L->Page, TEXT("+ 单独设置")); });
		// The cursor travels to the button first, as a hand would, then clicks.
		Add(TEXT("override: folder hover"), [L]()
		{
			const TSharedPtr<SWidget> Found = L->Find(L->Page, TEXT("添加文件夹…"), TEXT("hover"));
			if (Found.IsValid())
			{
				L->MoveTo(L->Center(Found.ToSharedRef()));
			}
		});
		Add(TEXT("override: folder menu"), [L]() { L->ClickText(L->Page, TEXT("添加文件夹…")); }, 10);
		Add(TEXT("override: folder"), [&Test, L]()
		{
			L->LogWindows(TEXT("after Add folder"));
			Test.AddInfo(FString::Printf(TEXT("[uilive] after Add folder: a menu is %s"), FSlateApplication::Get().AnyMenusVisible() ? TEXT("visible") : TEXT("not visible")));
			const TSharedPtr<SWindow> Menu = L->Menu();
			Test.TestTrue(TEXT("[uilive] Add folder opens a picker"), Menu.IsValid());
			if (!Menu.IsValid())
			{
				L->Shot(TEXT("05_no_folder_picker"));
			}
			if (Menu.IsValid())
			{
				L->Shot(TEXT("05_folder_picker"), Menu);
				// The content root, as the Chinese editor names it (/Game).
				L->Click(L->Find(Menu, TEXT("内容"), TEXT("folder picker")), TEXT("content folder"));
			}
		});
		Add(TEXT("override: type menu"), [&Test, L]()
		{
			Test.TestFalse(TEXT("[uilive] the folder picker closes after the pick"), L->Menu().IsValid());
			Test.TestTrue(TEXT("[uilive] the picked folder is a chip"), L->Texts(L->Page.ToSharedRef(), TEXT("/Game")).Num() > 0);
			L->ClickText(L->Page, TEXT("添加类型…"));
		}, 10);
		Add(TEXT("override: type search"), [&Test, L]()
		{
			const TSharedPtr<SWindow> Menu = L->Menu();
			Test.TestTrue(TEXT("[uilive] Add type opens a picker"), Menu.IsValid());
			if (Menu.IsValid())
			{
				L->Click(FirstOfType(Menu.ToSharedRef(), SearchBoxType), TEXT("class search"));
				L->Type(TEXT("Texture2D"));
			}
		}, 10);
		Add(TEXT("override: type"), [&Test, L]()
		{
			const TSharedPtr<SWindow> Menu = L->Menu();
			if (!Menu.IsValid())
			{
				return;
			}
			L->Shot(TEXT("06_type_picker"), Menu);
			// Asset types only: Texture2D is there, the light map textures and the factories around it are not.
			Test.TestEqual(TEXT("[uilive] the type picker lists no light map texture"), L->Texts(Menu.ToSharedRef(), TEXT("LightMapTexture2D")).Num(), 0);
			Test.TestEqual(TEXT("[uilive] the type picker lists no factory"), L->Texts(Menu.ToSharedRef(), TEXT("Texture2DFactoryNew")).Num(), 0);
			L->Click(L->Find(Menu, TEXT("Texture2D"), TEXT("type picker")), TEXT("Texture2D"));
		});
		Add(TEXT("override: add"), [&Test, L]()
		{
			Test.TestFalse(TEXT("[uilive] the type picker closes after the pick"), L->Menu().IsValid());
			L->ClickText(L->Page, TEXT("添加"));
		});
		Add(TEXT("override: tab"), [&Test, L]()
		{
			L->Shot(TEXT("07_override_tab"));
			Test.TestTrue(TEXT("[uilive] the new override has its own tab"), L->Texts(L->Page.ToSharedRef(), TEXT("/Game · Texture2D")).Num() > 0);
			Test.TestTrue(TEXT("[uilive] the override is saved"), L->ProfileText().Contains(TEXT("/Script/Engine.Texture2D")));
		});

		// Naming in a narrow window: the custom table opened and filtered by typing, the filter box keeping the focus.
		Add(TEXT("narrow"), [L]()
		{
			// Narrower only, never taller: offscreen, 5.2 keeps the window's first back buffer height and crops the rest.
			L->Window->Resize(FVector2D(640, 700));
			L->Page->SelectStandard(TEXT("Naming"));
		}, 6);
		Add(TEXT("scheme: open"), [L]() { L->Click(L->LineOf(TEXT("方案"), ComboType), TEXT("naming scheme")); });
		Add(TEXT("scheme: custom"), [L]()
		{
			if (const TSharedPtr<SWindow> Menu = L->Menu())
			{
				L->ClickText(Menu, TEXT("自定义…"));
			}
		});
		Add(TEXT("table: open"), [L]() { L->ClickText(L->Page, TEXT("展开编辑")); });
		Add(TEXT("table: filter"), [L]()
		{
			L->Click(FirstOfType(L->Page.ToSharedRef(), SearchBoxType), TEXT("table filter"));
			L->Type(TEXT("tex"));
		});
		Add(TEXT("table: filtered"), [&Test, L]()
		{
			L->Shot(TEXT("08_narrow_table"));
			const TSharedPtr<SWidget> Search = FirstOfType(L->Page.ToSharedRef(), SearchBoxType);
			Test.TestTrue(TEXT("[uilive] the filter box keeps the focus while typing"), L->FocusIsIn(Search));
			Test.TestTrue(TEXT("[uilive] the filter narrows the table"), L->Texts(L->Page.ToSharedRef(), TEXT("Texture2D")).Num() > 0
				&& L->Texts(L->Page.ToSharedRef(), TEXT("StaticMesh")).Num() == 0);
			// A narrow window wraps the long type names; the prefix, suffix and remove button of every row stay in view.
			const float PageRight = L->Page->GetCachedGeometry().GetAbsolutePosition().X + L->Page->GetCachedGeometry().GetAbsoluteSize().X;
			int32 Outside = 0;
			for (const TSharedRef<SWidget>& Remove : L->Texts(L->Page.ToSharedRef(), TEXT("×")))
			{
				const FGeometry& Geometry = Remove->GetCachedGeometry();
				Outside += Geometry.GetAbsolutePosition().X + Geometry.GetAbsoluteSize().X > PageRight + 1.f;
			}
			Test.TestEqual(TEXT("[uilive] in a narrow window every remove button stays inside the page"), Outside, 0);
		});

		Add(TEXT("close"), [L]() { L->Close(); }, 2);
		return Steps;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAssetDoctorUiLiveTest, "AssetDoctorOne.UiLive", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAssetDoctorUiLiveTest::RunTest(const FString& Parameters)
{
	using namespace UiLiveLocal;
	if (!FSlateApplication::IsInitialized() || GUsingNullRHI || !FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")))
	{
		// Real input moves the real mouse in an editor on screen: only offscreen, where the windows are virtual.
		AddInfo(TEXT("[uilive] skipped: needs -RenderOffscreen (run .\\Dev.ps1 shot)"));
		return true;
	}
	FString Dir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("UiShotDir="), Dir))
	{
		Dir = FPaths::ProjectSavedDir() / TEXT("UiShot");
	}
	IFileManager::Get().MakeDirectory(*Dir, true);

	// The flow edits the project's profile: it gets it back afterwards, and the language too.
	const FString File = FAssetDoctorProfileStore::GetProfilePath();
	FString Saved;
	const bool bHadFile = FFileHelper::LoadFileToString(Saved, *File);
	const FString Language = FInternationalization::Get().GetCurrentLanguage()->GetName();
	IFileManager::Get().Delete(*File, false, true, true);
	FInternationalization::Get().SetCurrentLanguage(TEXT("zh-Hans"));

	const TSharedRef<FLive> Live = MakeShared<FLive>(*this, Dir);
	TArray<FStep> Steps = MakeFlow(*this, Live);
	Steps.Add({ TEXT("restore"), [this, File, Saved, bHadFile, Language]()
	{
		FInternationalization::Get().SetCurrentLanguage(Language);
		IFileManager::Get().Delete(*File, false, true, true);
		if (bHadFile)
		{
			FFileHelper::SaveStringToFile(Saved, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}
		AddInfo(TEXT("[uilive] done"));
	}, 0 });
	ADD_LATENT_AUTOMATION_COMMAND(FRunSteps(MoveTemp(Steps)));
	return true;
}

#endif
