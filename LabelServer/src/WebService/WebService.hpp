#pragma once
#include <QObject>
#include <QThread>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QEventLoop>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QByteArray>
#include <QString>
#include <QXmlStreamReader>

#include <string>
#include <vector>
#include <deque>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cstddef>

#include "Config/Config.h"

/// 在专用 QThread 上运行的 SOAP 工作对象（QTimer/QEventLoop/QNAM 需在事件循环线程使用）。
class WebServiceWorker : public QObject
{
	Q_OBJECT

public:
	/// 最近一次请求的响应体；失败时为空
	QByteArray result;
	/// 最近一次请求的成功/失败描述；成功为空
	QString error;

public slots:
	void doRequest(const QString& url, const QString& body)
	{
		result.clear();
		error.clear();

		// 首次在 worker 线程内创建并长期持有（复用 keep-alive）；不能用成员初始化列表在主线程构造，否则线程亲和性不对。
		if (!m_manager)
			m_manager = new QNetworkAccessManager(this);

		const QByteArray postData = body.toUtf8();

		QTimer timer;
		timer.setInterval(30000);
		timer.setSingleShot(true);

		QNetworkRequest request(url);
		request.setHeader(QNetworkRequest::ContentTypeHeader, "text/xml;charset=utf-8");
		request.setHeader(QNetworkRequest::ContentLengthHeader, QByteArray::number(postData.size()));
		QNetworkReply* replay = m_manager->post(request, postData);

		QEventLoop eventLoop;
		const QMetaObject::Connection timerConn =
			connect(&timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit);
		const QMetaObject::Connection doneConn =
			connect(m_manager, &QNetworkAccessManager::finished, &eventLoop, &QEventLoop::quit);
		timer.start();
		eventLoop.exec();
		disconnect(timerConn);
		disconnect(doneConn);

		if (timer.isActive())
		{
			timer.stop();
			const auto err = replay->error();
			if (err != QNetworkReply::NoError)
			{
				error = replay->errorString();
			}
			else
			{
				result = replay->readAll();
			}
			replay->deleteLater();
		}
		else
		{
			replay->abort();
			replay->deleteLater();
			error = "Timeout";
		}
	}

private:
	QNetworkAccessManager* m_manager = nullptr; ///< 归属 worker 线程，随 this 析构
};

/// SOAP WebService 客户端（同步接口）：请求经 BlockingQueuedConnection 排队到本实例专有 QThread。
/// 实例由 WebServicePool 长期持有；result/error 共享，故每实例用 m_reqMutex 串行化，池内 N 实例并行。
class WebService : public QObject
{
	Q_OBJECT

public:
	WebService()
	{
		m_worker.moveToThread(&m_thread);
		m_thread.start();
	}

	~WebService()
	{
		m_thread.quit();
		m_thread.wait();
	}

	/// JSON 字符串值转义，避免用户输入破坏报文（SOAP 注入）。
	static QString escapeJson(QString v)
	{
		QString out;
		out.reserve(v.size() + 8);
		for (int i = 0; i < v.size(); ++i)
		{
			const QChar c = v.at(i);
			switch (c.unicode())
			{
			case '"':  out += QString("\\\""); break;
			case '\\': out += QString("\\\\"); break;
			case '\n': out += QString("\\n"); break;
			case '\r': out += QString("\\r"); break;
			case '\t': out += QString("\\t"); break;
			default:
				if (c.unicode() < 0x20)
					out += QString("\\u%1").arg(static_cast<unsigned int>(c.unicode()), 4, 16, QChar('0'));
				else
					out += c;
			}
		}
		return out;
	}

	/// XML 文本节点转义（<Input> 里是 JSON 文本，需转义 & < >）。
	static QString escapeXml(QString v)
	{
		v.replace('&', QString("&amp;"));
		v.replace('<', QString("&lt;"));
		v.replace('>', QString("&gt;"));
		return v;
	}

	/// @brief 请求 WMS 接口详情（同步）。失败时 errMsg 非空、返回空。
	QByteArray requestWoInfo(const QString& url, const QString& body, const std::string& woId, QString& errMsg)
	{
		// 直接拼接而非 QString::arg：链式 arg 会把替换值里的 %N 误当占位符再次处理
		const QString strJson = QString("{\"WoId\": \"")
			+ escapeJson(QString::fromStdString(woId)) + QString("\"}");
		return request(url, body, strJson, errMsg);
	}

	QByteArray requestOPenWoList(const QString& url, const QString& body, const std::string& oriLineId, const std::string& customerPo, QString& errMsg)
	{
		const QString strJson = QString("{\"OriLineId\": \"")
			+ escapeJson(QString::fromStdString(oriLineId))
			+ QString("\", \"CustomerPo\": \"")
			+ escapeJson(QString::fromStdString(customerPo))
			+ QString("\"}");
		return request(url, body, strJson, errMsg);
	}

	QByteArray requestOPenWoPO(const QString& url, const QString& body, const std::string& oriLineId, QString& errMsg)
	{
		const QString strJson = QString("{\"OriLineId\": \"")
			+ escapeJson(QString::fromStdString(oriLineId)) + QString("\"}");
		return request(url, body, strJson, errMsg);
	}

	static QString analysisResponseXml(const QByteArray& xml, const QString& resTag)
	{
		QString ret;
		QXmlStreamReader reader(xml);
		while (!reader.atEnd() && !reader.hasError())
		{
			reader.readNext();
			if (resTag == reader.name())
			{
				ret = reader.readElementText();
				break;
			}
		}
		return ret;
	}

private:
	QByteArray request(const QString& url, const QString& body, const QString& strJson, QString& errMsg)
	{
		// 清空 result 到读取结果须在同一把锁内（否则并发互相覆盖）；持锁等待 worker（最长 30s 超时）。
		std::lock_guard<std::mutex> lock(m_reqMutex);
		const QString postBody = body.arg(escapeXml(strJson));
		const bool invoked = QMetaObject::invokeMethod(&m_worker, "doRequest",
			Qt::BlockingQueuedConnection,
			Q_ARG(QString, url), Q_ARG(QString, postBody));
		if (!invoked)
		{
			// 线程未运行/槽未注册时静默返回 false，这里给出明确原因。
			errMsg = QStringLiteral("WebService worker 不可用(线程未运行或槽未注册)");
			return QByteArray();
		}
		errMsg = m_worker.error;
		return m_worker.result;
	}

private:
	QThread m_thread;
	WebServiceWorker m_worker;
	std::mutex m_reqMutex;
};

/// WebService 实例池：「空闲队列 + 条件变量」的借用/归还模型，进程生命周期内只创建一次。
///
/// @note 早期实现用 atomic 轮询取实例，存在队头阻塞：某个实例正被一个 30s 超时的 MES 请求占用时，
///       轮询仍会把它分给新请求（两者在 m_reqMutex 上串行），而真正的空闲实例却分不到请求，
///       并发升高时表现为「随机变慢」。现在改为只从空闲队列取、用完归还，
///       无空闲时在条件变量上排队（有上限，不会无限挂住工作线程）。
/// @note 池用 Meyers 静态对象，进程退出时自动析构（QThread.quit/wait 会被调用）。
///       即使退出阶段仍有租约持有，OS 回收兜底，不影响正常运行期行为。
class WebServicePool
{
public:
	/// @brief 借用凭据（RAII）：构造时持有实例，析构/移动赋值时自动归还。
	///        持有期间独占该实例，不会与其它请求共用。
	class Lease
	{
	public:
		Lease() = default;
		Lease(const Lease&) = delete;
		Lease& operator=(const Lease&) = delete;

		Lease(Lease&& other) noexcept
			: m_pool(other.m_pool), m_index(other.m_index)
		{
			other.m_pool = nullptr;
			other.m_index = 0;
		}

		Lease& operator=(Lease&& other) noexcept
		{
			if (this != &other)
			{
				release();
				m_pool = other.m_pool;
				m_index = other.m_index;
				other.m_pool = nullptr;
				other.m_index = 0;
			}
			return *this;
		}

		~Lease() { release(); }

		/// 是否借到实例；等待超时时为 false（此时 -> / * 不可用）。
		bool valid() const { return m_pool != nullptr; }
		explicit operator bool() const { return valid(); }

		WebService* operator->() const { return instance(); }
		WebService& operator*() const { return *instance(); }
		WebService* get() const { return instance(); }

		/// 提前归还（幂等）；一般不必手动调用，析构会自动归还。
		void release()
		{
			if (!m_pool) return;
			WebServicePool* const pool = m_pool;
			const size_t index = m_index;
			m_pool = nullptr;
			m_index = 0;
			pool->giveBack(index);
		}

	private:
		friend class WebServicePool;

		Lease(WebServicePool* pool, size_t index)
			: m_pool(pool), m_index(index)
		{
		}

		WebService* instance() const
		{
			return m_pool ? m_pool->m_instances[m_index].get() : nullptr;
		}

		WebServicePool* m_pool = nullptr; ///< 池常驻，指针始终有效
		size_t m_index = 0;
	};

	/// @brief 借用实例；池内无空闲时最多等待 waitMs 毫秒。
	/// @param waitMs 等待上限（毫秒），<=0 表示不等待、立即失败。
	/// @return 超时返回无效 Lease（valid()==false），调用方应转为「MES 繁忙」错误。
	static Lease acquire(int waitMs = Config::wsWaitTimeoutMs)
	{
		return pool().doAcquire(waitMs);
	}

private:
	WebServicePool()
	{
		int n = Config::wsPoolSize;
		if (n < 1) n = 1;
		if (n > 32) n = 32;
		m_instances.reserve(static_cast<size_t>(n));
		for (int i = 0; i < n; ++i)
		{
			m_instances.emplace_back(std::make_unique<WebService>());
			m_idle.push_back(static_cast<size_t>(i));
		}
	}

	static WebServicePool& pool()
	{
		static WebServicePool instance;
		return instance;
	}

	Lease doAcquire(int waitMs)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		if (m_idle.empty() && waitMs > 0)
		{
			// 只等「有人归还」，被唤醒后重新检查队列，避免惊群时误判
			const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
			m_cv.wait_until(lock, deadline, [this] { return !m_idle.empty(); });
		}

		if (m_idle.empty())
			return Lease(); // 超时或 waitMs<=0：交给调用方降级为业务错误

		const size_t index = m_idle.front();
		m_idle.pop_front();
		return Lease(this, index);
	}

	void giveBack(size_t index)
	{
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_idle.push_back(index); // 归还到队尾，轮转使用以保持连接 keep-alive 均被刷新
		}
		m_cv.notify_one();
	}

	std::vector<std::unique_ptr<WebService>> m_instances; ///< 实例本体，创建后不再增删
	std::deque<size_t> m_idle;                            ///< 空闲实例下标（FIFO 轮转）
	std::mutex m_mutex;
	std::condition_variable m_cv;
};
