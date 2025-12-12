#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QFileInfo>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>

// Original struct from your code
struct sFileRecord
{
    std::string FileName;
    std::string FilePath;
    long FileSize;
    std::string CreationDate;
    bool MarkedForDeletion = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void showAllFiles();
    void addNewFile();
    void uploadFile();  // New: Upload and save real file
    void deleteFile();
    void findFile();
    void exitApp();

private:
    QPushButton *btnShowFiles;
    QPushButton *btnAddFile;
    QPushButton *btnUploadFile;
    QPushButton *btnDeleteFile;
    QPushButton *btnFindFile;
    QPushButton *btnExit;
    QTableWidget *tableFiles;

    // Original functions from your code (integrated)
    std::vector<sFileRecord> LoadRecordsFromFile(std::string FileName);
    std::string ConvertRecordToLine(sFileRecord Record, std::string Separator = "#//#");
    sFileRecord ConvertLineToRecord(std::string Line, std::string Separator = "#//#");
    void SaveRecordsToFile(std::string FileName, std::vector<sFileRecord> vRecords);
    bool FindFileByName(std::string FileName, std::vector<sFileRecord> vRecords, sFileRecord& FoundRecord);
    bool DeleteFileByName(std::string FileName, std::vector<sFileRecord>& vRecords);
    void AddDataLineToFile(std::string FileName, std::string stDataLine);

    // New function for deleting real files
    bool DeleteActualFile(std::string filePath);

    const std::string StorageFileName = "MiniFileSystem.txt";
    const std::string FilesDir = "files/";
};

#endif // MAINWINDOW_H
