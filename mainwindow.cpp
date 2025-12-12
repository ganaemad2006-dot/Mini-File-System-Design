#include "mainwindow.h"
#include <QHeaderView>
#include <QInputDialog>
#include <QFormLayout>
#include <QDialogButtonBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Mini File System - GUI Version");
    setFixedSize(800, 600);

    btnShowFiles = new QPushButton("Show All Files");
    btnAddFile = new QPushButton("Add New File (Manual)");
    btnUploadFile = new QPushButton("Upload and Save File");
    btnDeleteFile = new QPushButton("Delete File");
    btnFindFile = new QPushButton("Find File");
    btnExit = new QPushButton("Exit");

    tableFiles = new QTableWidget();
    tableFiles->setColumnCount(4);
    tableFiles->setHorizontalHeaderLabels({"File Name", "Path", "Size (Bytes)", "Creation Date"});
    tableFiles->horizontalHeader()->setStretchLastSection(true);
    tableFiles->setVisible(false);

    QVBoxLayout *layout = new QVBoxLayout();
    layout->addWidget(btnShowFiles);
    layout->addWidget(btnAddFile);
    layout->addWidget(btnUploadFile);
    layout->addWidget(btnDeleteFile);
    layout->addWidget(btnFindFile);
    layout->addWidget(btnExit);
    layout->addWidget(tableFiles);

    QWidget *centralWidget = new QWidget();
    centralWidget->setLayout(layout);
    setCentralWidget(centralWidget);

    connect(btnShowFiles, &QPushButton::clicked, this, &MainWindow::showAllFiles);
    connect(btnAddFile, &QPushButton::clicked, this, &MainWindow::addNewFile);
    connect(btnUploadFile, &QPushButton::clicked, this, &MainWindow::uploadFile);
    connect(btnDeleteFile, &QPushButton::clicked, this, &MainWindow::deleteFile);
    connect(btnFindFile, &QPushButton::clicked, this, &MainWindow::findFile);
    connect(btnExit, &QPushButton::clicked, this, &MainWindow::exitApp);

    QDir dir;
    if (!dir.exists(QString::fromStdString(FilesDir))) {
        dir.mkpath(QString::fromStdString(FilesDir));
    }
}

MainWindow::~MainWindow() {}

void MainWindow::showAllFiles()
{
    tableFiles->setVisible(true);
    tableFiles->setRowCount(0);

    std::vector<sFileRecord> vRecords = LoadRecordsFromFile(StorageFileName);
    for (const auto& record : vRecords) {
        int row = tableFiles->rowCount();
        tableFiles->insertRow(row);
        tableFiles->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(record.FileName)));
        tableFiles->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(record.FilePath)));
        tableFiles->setItem(row, 2, new QTableWidgetItem(QString::number(record.FileSize)));
        tableFiles->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(record.CreationDate)));
    }
}

void MainWindow::addNewFile()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add New File (Manual)");

    QFormLayout form(&dialog);
    QLineEdit *editName = new QLineEdit(&dialog);
    QLineEdit *editPath = new QLineEdit(&dialog);
    QLineEdit *editSize = new QLineEdit(&dialog);
    QLineEdit *editDate = new QLineEdit(&dialog);

    form.addRow("File Name:", editName);
    form.addRow("Path:", editPath);
    form.addRow("Size (Bytes):", editSize);
    form.addRow("Creation Date (YYYY-MM-DD):", editDate);

    QDialogButtonBox buttonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, &dialog);
    form.addRow(&buttonBox);

    connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        sFileRecord record;
        record.FileName = editName->text().toStdString();
        record.FilePath = editPath->text().toStdString();
        record.FileSize = editSize->text().toLong();
        record.CreationDate = editDate->text().toStdString();

        AddDataLineToFile(StorageFileName, ConvertRecordToLine(record));
        QMessageBox::information(this, "Success", "File record added!");
    }
}

void MainWindow::uploadFile()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Select File to Upload", "", "All Files (*.*)");
    if (filePath.isEmpty()) return;

    QFileInfo fileInfo(filePath);
    QString fileName = fileInfo.fileName();
    QString destPath = QString::fromStdString(FilesDir) + fileName;

    if (QFile::copy(filePath, destPath)) {
        long fileSize = fileInfo.size();
        QString creationDate = QDateTime::currentDateTime().toString("yyyy-MM-dd");

        sFileRecord record;
        record.FileName = fileName.toStdString();
        record.FilePath = destPath.toStdString();
        record.FileSize = fileSize;
        record.CreationDate = creationDate.toStdString();

        AddDataLineToFile(StorageFileName, ConvertRecordToLine(record));
        QMessageBox::information(this, "Success", "File uploaded and saved!");
    } else {
        QMessageBox::warning(this, "Failed", "Failed to copy file!");
    }
}

void MainWindow::deleteFile()
{
    QString fileName = QInputDialog::getText(this, "Delete File", "Enter file name:");
    if (!fileName.isEmpty()) {
        std::vector<sFileRecord> vRecords = LoadRecordsFromFile(StorageFileName);
        sFileRecord found;
        if (FindFileByName(fileName.toStdString(), vRecords, found)) {
            if (DeleteActualFile(found.FilePath)) {
                if (DeleteFileByName(fileName.toStdString(), vRecords)) {
                    QMessageBox::information(this, "Success", "File and record deleted!");
                }
            } else {
                QMessageBox::warning(this, "Failed", "Failed to delete real file!");
            }
        } else {
            QMessageBox::warning(this, "Not Found", "File not found!");
        }
    }
}

void MainWindow::findFile()
{
    QString fileName = QInputDialog::getText(this, "Find File", "Enter file name:");
    if (!fileName.isEmpty()) {
        std::vector<sFileRecord> vRecords = LoadRecordsFromFile(StorageFileName);
        sFileRecord found;
        if (FindFileByName(fileName.toStdString(), vRecords, found)) {
            QString info = "Name: " + QString::fromStdString(found.FileName) + "\nPath: " + QString::fromStdString(found.FilePath) +
                           "\nSize: " + QString::number(found.FileSize) + "\nDate: " + QString::fromStdString(found.CreationDate);
            QMessageBox::information(this, "Found", info);
        } else {
            QMessageBox::warning(this, "Not Found", "File not found!");
        }
    }
}

void MainWindow::exitApp()
{
    close();
}

bool MainWindow::DeleteActualFile(std::string filePath)
{
    QFile file(QString::fromStdString(filePath));
    return file.remove();
}

// Original functions from your code (unchanged)
std::vector<sFileRecord> MainWindow::LoadRecordsFromFile(std::string FileName)
{
    std::vector<sFileRecord> vRecords;
    std::fstream MyFile(FileName, std::ios::in);
    if (MyFile.is_open())
    {
        std::string Line;
        sFileRecord Record;
        while (std::getline(MyFile, Line))
        {
            Record = ConvertLineToRecord(Line);
            vRecords.push_back(Record);
        }
        MyFile.close();
    }
    return vRecords;
}

std::string MainWindow::ConvertRecordToLine(sFileRecord Record, std::string Separator)
{
    std::string stRecord = "";
    stRecord += Record.FileName + Separator;
    stRecord += Record.FilePath + Separator;
    stRecord += std::to_string(Record.FileSize) + Separator;
    stRecord += Record.CreationDate;
    return stRecord;
}

sFileRecord MainWindow::ConvertLineToRecord(std::string Line, std::string Separator)
{
    sFileRecord Record;
    std::vector<std::string> vData;
    size_t pos = 0;
    std::string token;
    std::string s = Line;

    while ((pos = s.find(Separator)) != std::string::npos) {
        token = s.substr(0, pos);
        vData.push_back(token);
        s.erase(0, pos + Separator.length());
    }
    vData.push_back(s);

    if (vData.size() >= 4) {
        Record.FileName = vData[0];
        Record.FilePath = vData[1];
        try {
            Record.FileSize = std::stol(vData[2]);
        } catch (...) {
            Record.FileSize = 0;
        }
        Record.CreationDate = vData[3];
    }
    return Record;
}

void MainWindow::SaveRecordsToFile(std::string FileName, std::vector<sFileRecord> vRecords)
{
    std::fstream MyFile(FileName, std::ios::out);
    std::string DataLine;
    if (MyFile.is_open())
    {
        for (sFileRecord R : vRecords)
        {
            if (R.MarkedForDeletion == false)
            {
                DataLine = ConvertRecordToLine(R);
                MyFile << DataLine << std::endl;
            }
        }
        MyFile.close();
    }
}

bool MainWindow::FindFileByName(std::string FileName, std::vector<sFileRecord> vRecords, sFileRecord& FoundRecord)
{
    for (sFileRecord R : vRecords)
    {
        if (R.FileName == FileName)
        {
            FoundRecord = R;
            return true;
        }
    }
    return false;
}

bool MainWindow::DeleteFileByName(std::string FileName, std::vector<sFileRecord>& vRecords)
{
    sFileRecord Record;
    char Answer = 'y';  // Auto-confirm for GUI

    if (FindFileByName(FileName, vRecords, Record))
    {
        for (sFileRecord& R : vRecords)
        {
            if (R.FileName == FileName)
            {
                R.MarkedForDeletion = true;
                break;
            }
        }
        SaveRecordsToFile(StorageFileName, vRecords);
        return true;
    }
    return false;
}

void MainWindow::AddDataLineToFile(std::string FileName, std::string stDataLine)
{
    std::fstream MyFile(FileName, std::ios::out | std::ios::app);
    if (MyFile.is_open())
    {
        MyFile << stDataLine << std::endl;
        MyFile.close();
    }
}


