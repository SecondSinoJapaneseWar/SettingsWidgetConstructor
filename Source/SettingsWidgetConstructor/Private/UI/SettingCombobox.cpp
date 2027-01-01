// Copyright (c) Yevhenii Selivanov

#include "UI/SettingCombobox.h"
//---
#include "Data/SettingsDataAsset.h"
#include "MyUtilsLibraries/SWCWidgetUtilsLibrary.h"
#include "UI/SettingsWidget.h"
//---
#include "Algo/Compare.h"
#include "Components/Border.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Widgets/Input/SComboBox.h"
//---
#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingCombobox)

// Set the new combobox setting data for this widget
void USettingCombobox::SetComboboxData(const FSettingsCombobox& InComboboxData)
{
	ComboboxDataInternal = InComboboxData;
	RebuildOptions();
}

// Rebuild the visible choices when a dependent setting changes (monitor, window mode, etc.)
void USettingCombobox::SetComboboxMembers(const TArray<FText>& InMembers)
{
	if (!Algo::Compare(ComboboxDataInternal.Members, InMembers,
		[](const FText& A, const FText& B) { return A.EqualTo(B); }))
	{
		ComboboxDataInternal.Members = InMembers;
		RebuildOptions();
	}
}

void USettingCombobox::RebuildOptions()
{
	const int32 PreviousSelection = ComboboxWidget->GetSelectedIndex();
	ComboboxWidget->ClearOptions();
	for (int32 Index = 0; Index < ComboboxDataInternal.Members.Num(); ++Index)
	{
		ComboboxWidget->AddOption(FString::FromInt(Index));
	}
	ComboboxWidget->SetSelectedIndex(PreviousSelection);
}

// Internal function to change the value of this subwidget
void USettingCombobox::SetComboboxIndex(int32 InValue)
{
	ComboboxWidget->SetSelectedIndex(InValue);
	K2_OnSetComboboxIndex(InValue);
}

// Is the earliest point where the BindWidget properties are constructed
TSharedRef<SWidget> USettingCombobox::RebuildWidget()
{
	ComboboxWidget->OnGenerateWidgetEvent.BindDynamic(this, &ThisClass::OnConstructComboitem);
	return Super::RebuildWidget();
}

/*********************************************************************************************
 * Events and overrides
 ********************************************************************************************* */


// Called after the underlying slate widget is constructed
void USettingCombobox::NativeConstruct()
{
	Super::NativeConstruct();

	ComboboxWidget->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::OnSelectionChanged);
	SlateComboboxInternal = FSWCWidgetUtilsLibrary::GetSlateWidget<SComboboxString>(ComboboxWidget);
}

// Is executed every tick when widget is enabled
void USettingCombobox::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bIsComboboxOpenedLast = bIsComboboxOpenedInternal;
	bIsComboboxOpenedInternal = ComboboxWidget->IsOpen();

	if (bIsComboboxOpenedLast != bIsComboboxOpenedInternal)
	{
		OnMenuOpenChanged();
	}
}

// Called when a new item is selected in the combobox
void USettingCombobox::OnSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (SelectionType != ESelectInfo::Direct)
	{
		SettingsWidgetInternal->SetSettingComboboxIndex(GetSettingTag(), FCString::Atoi(*SelectedItem));
	}
}

// Called when the combobox is opened or closed/
void USettingCombobox::OnMenuOpenChanged()
{
	SettingsWidgetInternal->OnPlayUIClickSFX.ExecuteIfBound(this, TEXT("Press"));
}

// Assigns the text to the text widget
void USettingComboitem::SetItemTextValue(const FText& InText)
{
	ItemTextWidget->SetText(InText);
}

// Returns the text value of this comboitem
FText USettingComboitem::GetItemTextValue() const
{
	return ItemTextWidget->GetText();
}

// Assigns the text to the text widget
void USettingComboitem::ApplyTheme_Implementation(const FSettingsCombobox& ComboboxData)
{
	ItemTextWidget->SetJustification(ComboboxData.TextJustify);

	const USettingsDataAsset& SettingsDataAsset = USettingsDataAsset::Get();
	const FMiscThemeData& MiscThemeData = SettingsDataAsset.GetMiscThemeData();
	FSlateFontInfo ComboItemFont = MiscThemeData.TextElementFont;
	ComboItemFont.Size = 20.0f;
	ItemTextWidget->SetFont(ComboItemFont);
	ItemTextWidget->SetColorAndOpacity(MiscThemeData.TextElementColor);

	const FComboboxThemeData& ComboboxThemeData = SettingsDataAsset.GetComboboxThemeData();
	ItemBackgroundWidget->SetBrushColor(ComboboxThemeData.ItemBackgroundColor.GetSpecifiedColor());
}

// Is overridden to construct the combobox
void USettingCombobox::OnAddSetting(const FSettingsPicker& Setting)
{
	SetComboboxData(Setting.Combobox);
	ComboboxWidget->SetSelectedIndex(SettingsWidgetInternal->GetComboboxIndex(GetSettingTag()));
	Super::OnAddSetting(Setting);
}

UWidget* USettingCombobox::OnConstructComboitem(FString ItemTextId)
{
	// ClearOptions also clears the selected label.
	if (ItemTextId.IsEmpty())
	{
		return nullptr;
	}

	USettingComboitem* Item = CreateWidget<USettingComboitem>(this, USettingsDataAsset::Get().GetComboitemClass());
	Item->ApplyTheme(ComboboxDataInternal);
	Item->SetItemTextValue(ComboboxDataInternal.Members[FCString::Atoi(*ItemTextId)]);
	return Item;
}
