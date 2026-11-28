#pragma once
#include <QDialog>
#include <QString>

#include "models/Clothing.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

// Kullanıcının kendi kıyafetini eklediği form.
class AddClothingDialog : public QDialog {
    Q_OBJECT
public:
    AddClothingDialog(int newId, const QString& sourceDir, QWidget* parent = nullptr);

    // Dialog kabul edildikten sonra dolu bir Clothing döner (fotoğraf kopyalanmış olur).
    style::Clothing result() const { return result_; }

private slots:
    void choosePhoto();
    void accept() override;

private:
    int id_;
    QString sourceDir_;
    QString photoPath_;
    style::Clothing result_;

    QLineEdit* name_ = nullptr;
    QComboBox* category_ = nullptr;
    QComboBox* color_ = nullptr;
    QComboBox* style_ = nullptr;
    QComboBox* season_ = nullptr;
    QDoubleSpinBox* price_ = nullptr;
    QLineEdit* url_ = nullptr;
    QLabel* photoLabel_ = nullptr;
};