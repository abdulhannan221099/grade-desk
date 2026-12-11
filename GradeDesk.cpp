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

using namespace System::Security::Cryptography;

namespace {
ref class GradeFileCrypto abstract sealed
{
private:
    literal int SaltSize = 16;
    literal int IvSize = 16;
    literal int MacSize = 32;
    literal int HeaderSize = 36;
    literal int Iterations = 600000;

    static array<Byte>^ newRandom(int count)
    {
        array<Byte>^ data = gcnew array<Byte>(count);
        RandomNumberGenerator^ generator = RandomNumberGenerator::Create();
        try { generator->GetBytes(data); }
        finally { delete generator; }
        return data;
    }

    static void derive(String^ password, array<Byte>^ salt, array<Byte>^% encryption,
                       array<Byte>^% authentication)
    {
        if (String::IsNullOrWhiteSpace(password) || password->Length < 12)
            throw gcnew ArgumentException("Enter a passphrase of at least 12 characters.");
        Rfc2898DeriveBytes^ derivation = gcnew Rfc2898DeriveBytes(
            password, salt, Iterations, HashAlgorithmName::SHA256);
        try {
            encryption = derivation->GetBytes(32);
            authentication = derivation->GetBytes(32);
        } finally { delete derivation; }
    }

    static Aes^ makeCipher(array<Byte>^ key, array<Byte>^ iv)
    {
        Aes^ cipher = Aes::Create();
        cipher->Mode = CipherMode::CBC;
        cipher->Padding = PaddingMode::PKCS7;
        cipher->Key = key;
        cipher->IV = iv;
        return cipher;
    }

    static array<Byte>^ sign(array<Byte>^ key, array<Byte>^ data, int length)
    {
        HMACSHA256^ mac = gcnew HMACSHA256(key);
        try { return mac->ComputeHash(data, 0, length); }
        finally { delete mac; }
    }

    static array<Byte>^ transform(Aes^ cipher, array<Byte>^ data, int offset,
                                  int length, bool encrypt)
    {
        ICryptoTransform^ operation = encrypt ? cipher->CreateEncryptor() : cipher->CreateDecryptor();
        try { return operation->TransformFinalBlock(data, offset, length); }
        finally { delete operation; }
    }

public:
    static array<Byte>^ encryptText(String^ text, String^ password)
    {
        array<Byte>^ salt = newRandom(SaltSize);
        array<Byte>^ iv = newRandom(IvSize);
        array<Byte>^ key;
        array<Byte>^ auth;
        derive(password, salt, key, auth);
        Aes^ cipher = makeCipher(key, iv);
        array<Byte>^ plain = Encoding::UTF8->GetBytes(text);
        try {
            array<Byte>^ encrypted = transform(cipher, plain, 0, plain->Length, true);
            int dataSize = HeaderSize + encrypted->Length;
            array<Byte>^ result = gcnew array<Byte>(dataSize + MacSize);
            array<Byte>^ magic = Encoding::ASCII->GetBytes("GDE1");
            Buffer::BlockCopy(magic, 0, result, 0, 4);
            Buffer::BlockCopy(salt, 0, result, 4, SaltSize);
            Buffer::BlockCopy(iv, 0, result, 4 + SaltSize, IvSize);
            Buffer::BlockCopy(encrypted, 0, result, HeaderSize, encrypted->Length);
            array<Byte>^ signature = sign(auth, result, dataSize);
            Buffer::BlockCopy(signature, 0, result, dataSize, MacSize);
            return result;
        } finally {
            delete cipher;
            Array::Clear(plain, 0, plain->Length);
            Array::Clear(key, 0, key->Length);
            Array::Clear(auth, 0, auth->Length);
        }
    }

    static String^ decryptText(array<Byte>^ data, String^ password)
    {
        int encryptedSize = data->Length - HeaderSize - MacSize;
        if (encryptedSize < IvSize || encryptedSize % IvSize != 0 ||
            Encoding::ASCII->GetString(data, 0, 4) != "GDE1")
            throw gcnew InvalidDataException("This is not a Grade Desk encrypted file.");
        array<Byte>^ salt = gcnew array<Byte>(SaltSize);
        array<Byte>^ iv = gcnew array<Byte>(IvSize);
        Buffer::BlockCopy(data, 4, salt, 0, SaltSize);
        Buffer::BlockCopy(data, 4 + SaltSize, iv, 0, IvSize);
        array<Byte>^ key;
        array<Byte>^ auth;
        derive(password, salt, key, auth);
        try {
            int dataSize = data->Length - MacSize;
            array<Byte>^ expected = sign(auth, data, dataSize);
            int difference = 0;
            for (int i = 0; i < MacSize; ++i)
                difference |= expected[i] ^ data[dataSize + i];
            if (difference != 0)
                throw gcnew CryptographicException("Incorrect passphrase or damaged encrypted file.");
            Aes^ cipher = makeCipher(key, iv);
            try {
                array<Byte>^ plain = transform(cipher, data, HeaderSize, encryptedSize, false);
                try { return Encoding::UTF8->GetString(plain); }
                finally { Array::Clear(plain, 0, plain->Length); }
            } finally { delete cipher; }
        } finally {
            Array::Clear(key, 0, key->Length);
            Array::Clear(auth, 0, auth->Length);
        }
    }
};
}

ref class GradeDesk : public Form
{
private:
    DataGridView^ grid;
    ToolStripStatusLabel^ note;
    String^ opened;
    String^ destination;
    String^ passphrase;

    void errorMessage(String^ text)
    {
        MessageBox::Show(this, text, "Grade Desk", MessageBoxButtons::OK, MessageBoxIcon::Warning);
    }

    void loadFile(String^ path)
    {
        const bool encrypted = String::Equals(Path::GetExtension(path), ".gde", StringComparison::OrdinalIgnoreCase);
        String^ fileText = encrypted ? GradeFileCrypto::decryptText(File::ReadAllBytes(path), passphrase)
                                     : File::ReadAllText(path, Encoding::UTF8);
        const std::string data = toBytes(fileText);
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
        picker->Filter = "Student files (*.txt;*.gde)|*.txt;*.gde|All files (*.*)|*.*";
        picker->CheckFileExists = true;
        if (picker->ShowDialog(this) == System::Windows::Forms::DialogResult::OK)
        {
            try { loadFile(picker->FileName); }
            catch (Exception^ e) { errorMessage(e->Message); }
            catch (const std::exception& e) { errorMessage(toText(e.what())); }
        }
        delete picker;
    }

    void keyClicked(Object^, EventArgs^)
    {
        Form^ dialog = gcnew Form();
        dialog->Text = "Grade Desk passphrase";
        dialog->ClientSize = System::Drawing::Size(405, 119);
        dialog->StartPosition = FormStartPosition::CenterParent;
        dialog->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        dialog->MinimizeBox = false;
        dialog->MaximizeBox = false;
        Label^ label = gcnew Label();
        label->Text = "Enter a passphrase of at least 12 characters:";
        label->SetBounds(12, 12, 379, 20);
        TextBox^ secret = gcnew TextBox();
        secret->UseSystemPasswordChar = true;
        secret->SetBounds(12, 38, 379, 25);
        Button^ okay = gcnew Button();
        okay->Text = "Use passphrase";
        okay->DialogResult = System::Windows::Forms::DialogResult::OK;
        okay->SetBounds(153, 77, 125, 29);
        Button^ cancel = gcnew Button();
        cancel->Text = "Cancel";
        cancel->DialogResult = System::Windows::Forms::DialogResult::Cancel;
        cancel->SetBounds(286, 77, 105, 29);
        dialog->Controls->Add(label);
        dialog->Controls->Add(secret);
        dialog->Controls->Add(okay);
        dialog->Controls->Add(cancel);
        dialog->AcceptButton = okay;
        dialog->CancelButton = cancel;
        if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK)
        {
            if (String::IsNullOrWhiteSpace(secret->Text) || secret->Text->Length < 12)
                errorMessage("Enter a passphrase of at least 12 characters.");
            else
            {
                passphrase = secret->Text;
                note->Text = "Passphrase set for this session.";
            }
        }
        secret->Clear();
        delete dialog;
    }

    void clearKeyClicked(Object^, EventArgs^)
    {
        passphrase = nullptr;
        note->Text = "Passphrase cleared.";
    }

    void encryptClicked(Object^, EventArgs^)
    {
        if (String::IsNullOrEmpty(passphrase))
        {
            errorMessage("Set a passphrase in the File menu first.");
            return;
        }
        OpenFileDialog^ source = gcnew OpenFileDialog();
        source->Title = "Choose a plain-text student file to encrypt";
        source->Filter = "Student text files (*.txt)|*.txt";
        source->CheckFileExists = true;
        if (source->ShowDialog(this) != System::Windows::Forms::DialogResult::OK)
        {
            delete source;
            return;
        }
        String^ input = source->FileName;
        delete source;
        SaveFileDialog^ target = gcnew SaveFileDialog();
        target->Title = "Save an encrypted copy";
        target->Filter = "Encrypted Grade Desk files (*.gde)|*.gde";
        target->DefaultExt = "gde";
        target->AddExtension = true;
        target->FileName = Path::GetFileNameWithoutExtension(input) + ".gde";
        if (target->ShowDialog(this) == System::Windows::Forms::DialogResult::OK)
        {
            try {
                if (!String::Equals(Path::GetExtension(target->FileName), ".gde", StringComparison::OrdinalIgnoreCase))
                    throw gcnew InvalidDataException("Save the encrypted copy with the .gde extension.");
                String^ text = File::ReadAllText(input, Encoding::UTF8);
                // Check the student format before creating an encrypted copy.
                toGradeRows(toBytes(text));
                File::WriteAllBytes(target->FileName, GradeFileCrypto::encryptText(text, passphrase));
                note->Text = "Encrypted copy saved. The original file is unchanged.";
            } catch (Exception^ e) { errorMessage(e->Message); }
              catch (const std::exception& e) { errorMessage(toText(e.what())); }
        }
        delete target;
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
        files->DropDownItems->Add("Set passphrase...", nullptr, gcnew EventHandler(this, &GradeDesk::keyClicked));
        files->DropDownItems->Add("Clear passphrase", nullptr, gcnew EventHandler(this, &GradeDesk::clearKeyClicked));
        files->DropDownItems->Add("Encrypt student file...", nullptr, gcnew EventHandler(this, &GradeDesk::encryptClicked));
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

    bool smokeCrypto(String^ input, String^ output)
    {
        passphrase = "Grade Desk test passphrase";
        String^ original = File::ReadAllText(input, Encoding::UTF8);
        array<Byte>^ encrypted = GradeFileCrypto::encryptText(original, passphrase);
        if (!String::Equals(original, GradeFileCrypto::decryptText(encrypted, passphrase))) return false;
        array<Byte>^ second = GradeFileCrypto::encryptText(original, passphrase);
        if (Convert::ToBase64String(encrypted) == Convert::ToBase64String(second)) return false;
        try {
            GradeFileCrypto::decryptText(encrypted, "Wrong Grade Desk passphrase");
            return false;
        } catch (CryptographicException^) {}
        second[second->Length - 1] = static_cast<Byte>(second[second->Length - 1] ^ 1);
        try {
            GradeFileCrypto::decryptText(second, passphrase);
            return false;
        } catch (CryptographicException^) {}
        String^ path = output + ".gde";
        File::WriteAllBytes(path, encrypted);
        try { return smokeCheck(path, output); }
        finally {
            File::Delete(path);
            passphrase = nullptr;
        }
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
    if (arguments->Length == 3 && (arguments[0] == "--smoke-test" || arguments[0] == "--crypto-test"))
    {
        try
        {
            bool ok = arguments[0] == "--crypto-test"
                ? form->smokeCrypto(arguments[1], arguments[2])
                : form->smokeCheck(arguments[1], arguments[2]);
            delete form;
            return ok ? 0 : 1;
        }
        catch (Exception^) { return 2; }
        catch (const std::exception&) { return 3; }
    }
    Application::Run(form);
    return 0;
}
