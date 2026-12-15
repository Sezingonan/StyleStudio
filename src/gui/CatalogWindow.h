#pragma once
#include <QMainWindow>
#include <QPixmap>
#include <QString>

#include "managers/ClothingManager.h"
#include "managers/OutfitEditor.h"
#include "managers/OutfitManager.h"
#include "managers/RecommendationManager.h"
#include "managers/ReviewQueue.h"

class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QLabel;
class QScrollArea;
class QLineEdit;
class QStringListModel;
class QWidget;
class QResizeEvent;
class OutfitPanel;
class ReviewPanel;

// Katalog ekranı: arama, filtre, sıralama ve ürün kartları ızgarası.
class CatalogWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit CatalogWindow(const QString& sourceDir, QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void refresh();                              // filtreleri uygula, kartları yeniden çiz
    void updateSuggestions(const QString& text);  // Trie önerileri

private:
    QWidget* makeCard(const style::Clothing& c);
    QPixmap cardPixmap(const style::Clothing& c) const;
    void addToOutfit(int id);          // kategori kuralıyla kombine ekler
    void showRecommendations(int id);  // BFS önerileri penceresi
    void queueForLater(int id);        // inceleme sırasına ekler
    void addUserClothing();            // "Kıyafet ekle" formu
    bool saveClothes();                // clothes.json'u günceller
    void deleteUserClothing(int id);   // sadece kullanıcının eklediği ürünler

    QString sourceDir_;
    style::ClothingManager items_;
    style::RecommendationManager recommender_{items_};  // BFS önerileri
    style::OutfitEditor editor_;  // üzerinde çalışılan kombin
    style::OutfitManager outfits_;  // kayıtlı kombinler
    OutfitPanel* panel_ = nullptr;
    style::ReviewQueue reviewQueue_;  // "sonra bak" sırası (Queue)
    ReviewPanel* reviewPanel_ = nullptr;

    QLineEdit* search_ = nullptr;
    QComboBox* category_ = nullptr;
    QComboBox* color_ = nullptr;
    QComboBox* sort_ = nullptr;
    QDoubleSpinBox* minPrice_ = nullptr;
    QDoubleSpinBox* maxPrice_ = nullptr;
    QLabel* resultLabel_ = nullptr;
    QWidget* gridHost_ = nullptr;
    QGridLayout* grid_ = nullptr;
    QScrollArea* scroll_ = nullptr;
    int cardWidth_ = 200;
    QStringListModel* suggestModel_ = nullptr;
};