#pragma once
#include <QMainWindow>
#include <QSqlDatabase>

class QLineEdit;
class QTableView;
class QSqlQueryModel;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow();
    void openBase(QString path);

private slots:
    void addAccount();
    void removeAccount();
    void showAccounts();

private:
    QSqlDatabase db;
    QSqlQueryModel *model;
    QTableView *table;
    QLineEdit *owner, *type, *currency;
    QSpinBox *months, *number;
    QDoubleSpinBox *balance, *rate;
    QComboBox *filter, *sort;
    QLabel *status;
};
