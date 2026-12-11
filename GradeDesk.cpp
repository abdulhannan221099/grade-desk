#include "ReportBridge.h"
#include <exception>
#include <string>

using namespace System;
using namespace System::Drawing;
using namespace System::IO;
using namespace System::Text;
using namespace System::Windows::Forms;

namespace {
std::string toBytes(String^ text)
{
    array<Byte>^ bytes = Encoding::UTF8->GetBytes(text);
    std::string result(bytes->Length, '\0');
    for (int i = 0; i < bytes->Length; ++i) result[i] = static_cast<char>(bytes[i]);
    return result;
}

String^ toText(const std::string& result)
{
    array<Byte>^ bytes = gcnew array<Byte>(static_cast<int>(result.size()));
    for (int i = 0; i < bytes->Length; ++i) bytes[i] = static_cast<Byte>(result[i]);
    return Encoding::UTF8->GetString(bytes);
}
}

ref class GradeDesk : public Form
{
private:
    DataGridView^ grid;
    ToolStripStatusLabel^ note;
    String^ opened;
    String^ destination;

    void errorMessage(String^ text)
    {
        MessageBox::Show(this, text, "Grade Desk", MessageBoxButtons::OK, MessageBoxIcon::Warning);
    }

    void loadFile(String^ path)
    {
        const std::string data = toBytes(File::ReadAllText(path, Encoding::UTF8));
        String^ rows = toText(toGradeRows(data));
        grid->Rows->Clear();
        array<Char>^ newline = gcnew array<Char>{L'\n'};
        array<Char>^ tab = gcnew array<Char>{L'\t'};
        for each (String^ row in rows->Split(newline, StringSplitOptions::RemoveEmptyEntries))
        {
            array<String^>^ values = row->Split(tab);
            if (values->Length != 6) throw gcnew InvalidDataException("A grade row could not be displayed.");
            array<Object^>^ cells = gcnew array<Object^>(6);
            for (int i = 0; i < cells->Length; ++i) cells[i] = values[i];
            grid->Rows->Add(cells);
        }
        opened = path;
        if (String::Equals(path, destination, StringComparison::OrdinalIgnoreCase)) destination = nullptr;
        note->Text = String::Format("{0} student records from {1}", grid->Rows->Count, Path::GetFileName(path));
    }

    String^ visibleTable()
    {
        StringBuilder^ table = gcnew StringBuilder();
        table->AppendLine("First name\tSurname\tAverage\tMedian\tAverage result\tMedian result");
        for each (DataGridViewRow^ row in grid->Rows)
        {
            for (int column = 0; column < grid->Columns->Count; ++column)
            {
                if (column != 0) table->Append(L'\t');
                table->Append(Convert::ToString(row->Cells[column]->Value));
            }
            table->AppendLine();
        }
        return table->ToString();
    }

    void openClicked(Object^, EventArgs^)
    {
        OpenFileDialog^ picker = gcnew OpenFileDialog();
        picker->Filter = "Student text files (*.txt)|*.txt|All files (*.*)|*.*";
        picker->CheckFileExists = true;
        if (picker->ShowDialog(this) == System::Windows::Forms::DialogResult::OK)
        {
            try { loadFile(picker->FileName); }
            catch (Exception^ e) { errorMessage(e->Message); }
            catch (const std::exception& e) { errorMessage(toText(e.what())); }
        }
        delete picker;
    }

    bool pickOutput()
    {
        SaveFileDialog^ picker = gcnew SaveFileDialog();
        picker->Filter = "Tab-separated report (*.tsv)|*.tsv|Text file (*.txt)|*.txt";
        picker->DefaultExt = "tsv";
        picker->AddExtension = true;
        picker->FileName = "grade-report.tsv";
        if (picker->ShowDialog(this) != System::Windows::Forms::DialogResult::OK)
        {
            delete picker;
            return false;
        }
        String^ candidate = picker->FileName;
        delete picker;
        if (String::Equals(opened, candidate, StringComparison::OrdinalIgnoreCase))
        {
            errorMessage("Choose a different file so the input remains unchanged.");
            return false;
        }
        destination = candidate;
        note->Text = "Export file: " + Path::GetFileName(destination);
        return true;
    }

    void chooseClicked(Object^, EventArgs^) { pickOutput(); }

    void saveClicked(Object^, EventArgs^)
    {
        if (grid->Rows->Count == 0) { errorMessage("Open a student file before exporting."); return; }
        if (String::IsNullOrEmpty(destination) && !pickOutput()) return;
        try
        {
            File::WriteAllText(destination, visibleTable(), Encoding::UTF8);
            note->Text = "Exported " + Path::GetFileName(destination);
            // After a write, require the normal overwrite prompt for another save.
            destination = nullptr;
        }
        catch (Exception^ e) { errorMessage(e->Message); }
    }

    void aboutClicked(Object^, EventArgs^)
    {
        MessageBox::Show(this, "Grade Desk\nSystems Programming\nAbdul Hannan | VVK", "About Grade Desk");
    }

    void exitClicked(Object^, EventArgs^) { Close(); }

public:
    GradeDesk()
    {
        Text = "Grade Desk";
        ClientSize = System::Drawing::Size(870, 430);
        MinimumSize = System::Drawing::Size(650, 310);
        StartPosition = FormStartPosition::CenterScreen;

        MenuStrip^ menus = gcnew MenuStrip();
        ToolStripMenuItem^ files = gcnew ToolStripMenuItem("&File");
        files->DropDownItems->Add("&Open student file", nullptr, gcnew EventHandler(this, &GradeDesk::openClicked));
        files->DropDownItems->Add("&Choose export file", nullptr, gcnew EventHandler(this, &GradeDesk::chooseClicked));
        files->DropDownItems->Add("&Save displayed grades", nullptr, gcnew EventHandler(this, &GradeDesk::saveClicked));
        files->DropDownItems->Add(gcnew ToolStripSeparator());
        files->DropDownItems->Add("E&xit", nullptr, gcnew EventHandler(this, &GradeDesk::exitClicked));
        menus->Items->Add(files);
        menus->Items->Add("&About", nullptr, gcnew EventHandler(this, &GradeDesk::aboutClicked));

        StatusStrip^ status = gcnew StatusStrip();
        note = gcnew ToolStripStatusLabel("Open a student file to begin.");
        status->Items->Add(note);

        grid = gcnew DataGridView();
        grid->Dock = DockStyle::Fill;
        grid->ReadOnly = true;
        grid->AllowUserToAddRows = false;
        grid->AllowUserToDeleteRows = false;
        grid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
        grid->RowHeadersVisible = false;
        grid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
        grid->AlternatingRowsDefaultCellStyle->BackColor = Color::AliceBlue;
        grid->Columns->Add("first", "First name");
        grid->Columns->Add("last", "Surname");
        grid->Columns->Add("average", "Average grade");
        grid->Columns->Add("median", "Median grade");
        grid->Columns->Add("averageResult", "Average result");
        grid->Columns->Add("medianResult", "Median result");
        for each (DataGridViewColumn^ column in grid->Columns)
            column->SortMode = DataGridViewColumnSortMode::NotSortable;

        Controls->Add(grid);
        Controls->Add(status);
        Controls->Add(menus);
        MainMenuStrip = menus;
    }

    bool smokeCheck(String^ input, String^ output)
    {
        if (Handle == IntPtr::Zero) return false;
        loadFile(input);
        String^ text = visibleTable();
        File::WriteAllText(output, text, Encoding::UTF8);
        return grid->Rows->Count == 2 && text->Contains("4.73\t5.80\tFail\tPass") &&
               text->Contains("5.00\t5.00\tPass\tPass") &&
               File::ReadAllText(output, Encoding::UTF8) == text;
    }
};

[STAThreadAttribute]
int main(array<String^>^ arguments)
{
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    GradeDesk^ form = gcnew GradeDesk();
    if (arguments->Length == 3 && arguments[0] == "--smoke-test")
    {
        try
        {
            bool ok = form->smokeCheck(arguments[1], arguments[2]);
            delete form;
            return ok ? 0 : 1;
        }
        catch (Exception^) { return 2; }
        catch (const std::exception&) { return 3; }
    }
    Application::Run(form);
    return 0;
}
