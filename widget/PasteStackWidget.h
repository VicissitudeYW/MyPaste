// input: ClipboardApplication queue commands and Qt Widgets controls.
// output: Displays the temporary Paste Stack queue with collection and native drag controls.
// pos: Widget-layer view owned by MPasteWidget.
// update: Keep this header comment current; directory documentation follows the Widgets host design.
#ifndef MPASTE_PASTESTACKWIDGET_H
#define MPASTE_PASTESTACKWIDGET_H

#include <QDialog>
#include <QPointer>
#include <QString>

class ClipboardApplication;
class QLabel;
class QListView;
class QPushButton;
class PasteStackSession;

class PasteStackWidget final : public QDialog {
    Q_OBJECT

public:
    explicit PasteStackWidget(ClipboardApplication *application, QWidget *parent = nullptr);

    QString selectedEntryId() const;
    void setCollecting(bool collecting);
    void setPasteAllEnabled(bool enabled);
    void setPasteNextLabel(const QString &label);
    void setStatusText(const QString &text);

signals:
    void collectingRequested(bool collecting);
    void pasteEntryRequested(const QString &entryId);
    void pasteAllRequested();
    void clearRequested();

protected:
    void reject() override;
    void closeEvent(QCloseEvent *event) override;

private:
    void updateControls();

    QPointer<ClipboardApplication> application_;
    QPointer<PasteStackSession> session_;
    QListView *entriesView_ = nullptr;
    QLabel *countLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QPushButton *collectButton_ = nullptr;
    QPushButton *moveUpButton_ = nullptr;
    QPushButton *moveDownButton_ = nullptr;
    QPushButton *pasteAllButton_ = nullptr;
    QPushButton *pasteNextButton_ = nullptr;
    QPushButton *undoButton_ = nullptr;
    QPushButton *clearButton_ = nullptr;
    bool collecting_ = false;
    bool pasteAllAvailable_ = true;
};

#endif // MPASTE_PASTESTACKWIDGET_H
