#include "PwdDlg.h"
#include "Service/LabelPwdService.h"
#include "AppData/AppData.h"

PwdDlg::PwdDlg(QWidget* parent) : QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
	_init();
}

PwdDlg::~PwdDlg() {}

void PwdDlg::_init()
{
	// 第三个参数必须是 this：不带 context 的 connect 在对话框销毁后仍会回调，
	// lambda 里的 this 已经析构
	connect(ui.lineEdit_userID, &QLineEdit::textChanged, this,
	        [this](const QString&) { ui.label_status->setText(""); });

	connect(ui.lineEdit_pwd, &QLineEdit::textChanged, this, [this](const QString&) { ui.label_status->setText(""); });
}

void PwdDlg::on_btn_ok_clicked()
{
	const QString userID = ui.lineEdit_userID->text().trimmed();
	const QString pwd = ui.lineEdit_pwd->text();

	if (userID.isEmpty() || pwd.isEmpty())
	{
		ui.label_status->setText("请输入账号和密码");
		return;
	}

	LabelPwdService srv;
	QString err;
	const auto& ret = srv.getUserPermission(userID, pwd, &err);
	if (ret.permission == -1 && !err.isEmpty())
	{
		// 连接失败/服务端异常与密码错误区分开，避免误报"账号或密码错误"并消耗重试次数
		ui.label_status->setText(QString("无法连接服务器：%1").arg(err));
		return;
	}
	if (ret.permission == -1)
	{
		// 客户端只做基础限次，真正的口令校验/锁定应在服务端完成
		if (++_failedCount >= kMaxFailedCount)
		{
			ui.label_status->setText(QString("连续 %1 次密码错误，请重新登录").arg(kMaxFailedCount));
			reject();
			return;
		}

		ui.label_status->setText(QString("账号或密码错误!（第 %1/%2 次）").arg(_failedCount).arg(kMaxFailedCount));
		return;
	}

	_failedCount = 0;
	if (0 == ret.permission)
	{
		authority = Authority::Primary;
	}
	else if (1 == ret.permission)
	{
		authority = Authority::Intermediate;
	}
	else
	{
		authority = Authority::Senior;
	}

	AppData::instance().userID = userID;

	accept();
}