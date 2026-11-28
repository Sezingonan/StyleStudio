#pragma once
#include <QString>
#include <QWidget>

#include "managers/ClothingManager.h"
#include "managers/ReviewQueue.h"

class QLabel;
class QListWidget;
class QPushButton;

// "Sonra bak" sırası: FIFO listesi ve sıradakini inceleme.
class ReviewPanel : public QWidget {
    Q_OBJECT
public:
    ReviewPanel(const style::ClothingManager& items, style::ReviewQueue& queue,
                const QString& sourceDir, QWidget* parent = nullptr);

    void refresh();  // sıra değişince çağrılır

signals:
    void message(const QString& text);
    void addToOutfitRequested(int id);

private:
    void processNext();

    const style::ClothingManager& items_;
    style::ReviewQueue& queue_;
    QString sourceDir_;
    int current_ = 0;  // şu an incelenen ürünün ID'si (0 = yok)

    QListWidget* list_ = nullptr;
    QLabel* image_ = nullptr;
    QLabel* info_ = nullptr;
    QPushButton* addBtn_ = nullptr;
};