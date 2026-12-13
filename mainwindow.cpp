#include "mainwindow.h"
#include <QtWidgets>
#include <QtSql>

MainWindow::MainWindow()
{
    setWindowTitle("Банковские счета");
    resize(940, 610);
    auto page = new QWidget;
    setCentralWidget(page);
    auto layout = new QVBoxLayout(page);
    auto top = new QHBoxLayout;
    layout->addLayout(top);
    auto create = new QPushButton("Создать базу");
    auto open = new QPushButton("Открыть базу");
    status = new QLabel("Выберите файл базы данных");
    top->addWidget(create);
    top->addWidget(open);
    top->addWidget(status, 1);

    auto panel = new QWidget;
    layout->addWidget(panel, 1);
    auto box = new QVBoxLayout(panel);
    box->setContentsMargins(0,0,0,0);
    panel->setEnabled(false);
    auto row = new QHBoxLayout;
    box->addLayout(row);
    filter = new QComboBox;
    filter->addItems({"Все счета", "Рубли", "Рубли свыше 50 000"});
    sort = new QComboBox;
    sort->addItems({"Без сортировки", "Баланс по возрастанию", "Баланс по убыванию"});
    row->addWidget(new QLabel("Показать"));
    row->addWidget(filter, 1);
    row->addWidget(new QLabel("Порядок"));
    row->addWidget(sort, 1);

    table = new QTableView;
    model = new QSqlQueryModel(this);
    table->setModel(model);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    box->addWidget(table, 1);

    auto fields = new QGridLayout;
    box->addLayout(fields);
    owner = new QLineEdit;
    type = new QLineEdit;
    currency = new QLineEdit("RUB");
    currency->setMaxLength(3);
    balance = new QDoubleSpinBox;
    balance->setRange(0, 999999999.99);
    rate = new QDoubleSpinBox;
    rate->setMaximum(100);
    months = new QSpinBox;
    months->setMaximum(1200);
    QStringList names = {"Владелец","Тип счёта","Валюта","Баланс","Ставка, %","Срок, мес."};
    QList<QWidget*> inputs = {owner,type,currency,balance,rate,months};
    for (int i = 0; i < 6; i++) {
        fields->addWidget(new QLabel(names[i]), 0, i);
        fields->addWidget(inputs[i], 1, i);
        fields->setColumnStretch(i, 1);
    }
    auto bottom = new QHBoxLayout;
    box->addLayout(bottom);
    auto add = new QPushButton("Добавить счёт");
    auto remove = new QPushButton("Удалить по ID");
    number = new QSpinBox;
    number->setRange(1, 2147483647);
    bottom->addWidget(add);
    bottom->addStretch();
    bottom->addWidget(new QLabel("ID"));
    bottom->addWidget(number);
    bottom->addWidget(remove);

    db = QSqlDatabase::addDatabase("QSQLITE");
    connect(create, &QPushButton::clicked, this, [this] {
        QString path = QFileDialog::getSaveFileName(this,"Новая база","","SQLite (*.db)");
        if (path.isEmpty()) return;
        if (!path.endsWith(".db", Qt::CaseInsensitive)) path += ".db";
        if (QFile::exists(path)) {
            QMessageBox::information(this,"База","Выберите новое имя файла");
            return;
        }
        openBase(path);
    });
    connect(open, &QPushButton::clicked, this, [this] {
        openBase(QFileDialog::getOpenFileName(this,"Открыть базу","","SQLite (*.db *.sqlite)"));
    });
    connect(add, &QPushButton::clicked, this, &MainWindow::addAccount);
    connect(remove, &QPushButton::clicked, this, &MainWindow::removeAccount);
    connect(filter, &QComboBox::currentIndexChanged, this, &MainWindow::showAccounts);
    connect(sort, &QComboBox::currentIndexChanged, this, &MainWindow::showAccounts);
    connect(table, &QTableView::clicked, this, [this](QModelIndex index) {
        number->setValue(index.siblingAtColumn(0).data().toInt());
    });
}

void MainWindow::openBase(QString path)
{
    if (path.isEmpty()) return;
    model->clear();
    table->parentWidget()->setEnabled(false);
    db.close();
    status->setText("База не открыта");
    bool newFile = !QFile::exists(path);
    db.setDatabaseName(path);
    if (!db.open()) {
        QMessageBox::warning(this,"Ошибка",db.lastError().text());
        return;
    }
    QSqlQuery q(db);
    if (newFile)
        q.exec("CREATE TABLE accounts (id INTEGER PRIMARY KEY, owner TEXT NOT NULL,"
               "type TEXT, currency TEXT, balance REAL, rate REAL, months INTEGER)");
    if (!q.exec("SELECT id,owner,type,currency,balance,rate,months FROM accounts LIMIT 0")) {
        QMessageBox::warning(this,"Ошибка","В файле нет подходящей таблицы accounts");
        return;
    }
    table->parentWidget()->setEnabled(true);
    filter->setCurrentIndex(0);
    sort->setCurrentIndex(0);
    showAccounts();
}

void MainWindow::showAccounts()
{
    QString sql = "SELECT id,owner,type,currency,balance,rate,months FROM accounts";
    if (filter->currentIndex() == 1) sql += " WHERE currency='RUB'";
    if (filter->currentIndex() == 2) sql += " WHERE currency='RUB' AND balance>50000";
    if (sort->currentIndex() == 1) sql += " ORDER BY balance ASC";
    if (sort->currentIndex() == 2) sql += " ORDER BY balance DESC";
    model->setQuery(sql, db);
    if (model->lastError().isValid()) {
        QMessageBox::warning(this,"Ошибка",model->lastError().text());
        return;
    }
    while (model->canFetchMore()) model->fetchMore();
    QStringList labels = {"ID","Владелец","Тип счёта","Валюта","Баланс","Ставка, %","Срок, мес."};
    for (int i = 0; i < labels.size(); i++)
        model->setHeaderData(i, Qt::Horizontal, labels[i]);
    status->setText(QFileInfo(db.databaseName()).fileName() +
                    "    •    Показано счетов: " + QString::number(model->rowCount()));
}

void MainWindow::addAccount()
{
    QString code = currency->text().trimmed().toUpper();
    if (owner->text().trimmed().isEmpty() || type->text().trimmed().isEmpty()
        || !QRegularExpression("^[A-Z]{3}$").match(code).hasMatch()) {
        QMessageBox::warning(this,"Ошибка","Укажите владельца, тип и код валюты из трёх букв");
        return;
    }
    QSqlQuery q(db);
    q.prepare("INSERT INTO accounts(owner,type,currency,balance,rate,months) VALUES(?,?,?,?,?,?)");
    q.addBindValue(owner->text().trimmed());
    q.addBindValue(type->text().trimmed());
    q.addBindValue(code);
    q.addBindValue(balance->value());
    q.addBindValue(rate->value());
    q.addBindValue(months->value());
    if (!q.exec()) {
        QMessageBox::warning(this,"Ошибка",q.lastError().text());
        return;
    }
    number->setValue(q.lastInsertId().toInt());
    filter->setCurrentIndex(0);
    showAccounts();
    owner->clear();
}

void MainWindow::removeAccount()
{
    int id = number->value();
    if (QMessageBox::question(this,"Удаление","Удалить счёт № " + QString::number(id) + "?")
        != QMessageBox::Yes) return;
    QSqlQuery q(db);
    q.prepare("DELETE FROM accounts WHERE id=?");
    q.addBindValue(id);
    if (!q.exec()) QMessageBox::warning(this,"Ошибка",q.lastError().text());
    else if (!q.numRowsAffected()) QMessageBox::information(this,"Удаление","Счёт не найден");
    showAccounts();
}
