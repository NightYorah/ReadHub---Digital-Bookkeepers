#include "uploadwindow.h"
#include "./ui_uploadwindow.h"
#include "QMessageBox"
#include "QFileDialog"
#include <QCheckBox>
#include <fpdfview.h>
#include <fpdf_doc.h>
#include "readwindow.h"
#include "mainwindow.h"

UploadWindow::UploadWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::UploadWindow)
{
{
    ui->setupUi(this);

//Hides these buttons until they are needed
    ui->Load_FP->hide();
    ui->Back2Main->hide();

    // Visibility option: public books can be seen by every account, private ones only by you
    publicCheck = new QCheckBox(tr("Public (other users can see this book)"), this);
    publicCheck->setChecked(true);
    ui->verticalLayout_2->insertWidget(ui->verticalLayout_2->indexOf(ui->File_Path) + 1, publicCheck);

    FPDF_LIBRARY_CONFIG config{};
    config.version = 2;
    FPDF_InitLibraryWithConfig(&config);

    //START HERE FOR TESTING, THIS OVERALL FUNCTION OPENS A FILE PATH AND SAVES IT AND ITS METADATA
    //When Upload_Button pressed, opens file explorer
    connect(ui->Upload_Button, &QPushButton::clicked, this, [this]{
        fileName = QFileDialog::getOpenFileName(this, tr("Choose a PDF"), QString(), tr ("PDF Files (*.pdf)"));

//If no file is selected, goes back to the upload menu
    if(fileName.isEmpty())
    {
        ui->File_Path->clear();
        ui->Load_FP->hide();
        ui->Back2Main->show();
        return;
    }

    const QByteArray pathBytes = fileName.toUtf8(); //translates the file path into raw bytes as FPDF_LoadDocument does not accept QStrings
    FPDF_DOCUMENT book = FPDF_LoadDocument(pathBytes.constData(), nullptr);

    //Error message for a PDF not being loaded correctly
    if(!book)
    {
        QMessageBox::warning(this, tr("PDF ERROR"), tr("Could not open the PDF"));
        return;
    }

    //Clears journey to ensure that every new upload is fresh
    journey = FileUpload();
    journey.filePath = fileName;

    //PART OF THE TESTING COULD INCLUDE HOW THE METADATA ISN'T GRABBED PROPERLY
    //Grabs the metadata of the PDF, allowing us to display the author, title, etc automatically instead of manual input
    unsigned long len = FPDF_GetMetaText(book, "Title", nullptr, 0);
    if (len > 2)
    {
        QByteArray buf(static_cast<int>(len), 0);
        FPDF_GetMetaText(book, "Title", buf.data(), len);
        journey.book_title = QString::fromUtf16(reinterpret_cast<const char16_t *>(buf.constData()));
    }

    len = FPDF_GetMetaText(book, "Author", nullptr, 0);
    if (len > 2)
    {
        QByteArray buf(static_cast<int>(len), 0);
        FPDF_GetMetaText(book, "Author", buf.data(), len);
        journey.book_author = QString::fromUtf16(reinterpret_cast<const char16_t *>(buf.constData()));
    }

    ui->Load_FP->show();

    //const int pageCount = FPDF_GetPageCount(book); unused but syntax might be useful later


    FPDF_CloseDocument(book);

    ui->File_Path->setText(fileName);
    }
    );

    //TESTING COULD INCLUDE SEEING HOW METADATA IS CARRIED ACROSS WINDOWS, THIS APPEND IS CONNECTED TO A LIST MADE IN uploadwindow.h (book_metadata)
    //This pushes all the metadata to the mainwindow.cpp side of the application for it to be able to access it
    connect(ui->Load_FP, &QPushButton::clicked, this, [this]()
    {

        if (fileName.isEmpty()) return;
        journey.isPublic = publicCheck->isChecked();
        book_metadata.append(journey);
        QMessageBox::information(this, tr("Upload"), tr("PDF Uploaded"));
        ui->Back2Main->show();
    });
}
}

UploadWindow::~UploadWindow()
{
    delete ui;
}

//Allows the user to navigate back to the main menu
//THIS IS WHERE THE LIST IN uploadwindow.h IS CONNECTED TO THE LIST IN mainwindow.h (setBooks)
void UploadWindow::on_Back2Main_clicked()
{
    MainWindow *w = new MainWindow();
    w->setBooks(book_metadata);
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->show();
    this->close();
}

