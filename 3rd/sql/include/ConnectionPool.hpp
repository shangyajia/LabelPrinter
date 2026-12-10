#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <tuple>
/**
 * 数据库连接池
 */
template <typename DB>
class ConnectionPool
{
private:
    std::queue<std::shared_ptr<DB>> connections;//所有的连接对象
    std::mutex mutex;//互斥锁
    std::condition_variable conditionVariable;//条件变量

    std::once_flag onceFlag;//执行一次标志
    int maxWaitTime = 10;//最大等待时间
    int minConnectionNum = 1;//最小连接数
    int maxConnectionNum = 20;//最大连接数
    int currentConnectionNum = 0;//当前池中的连接数

    ConnectionPool() = default;
	~ConnectionPool() = default;
    ConnectionPool(const ConnectionPool&) = delete;
    ConnectionPool& operator=(const ConnectionPool&) = delete;

public:
	static ConnectionPool<DB>& instance() 
    {
		static ConnectionPool<DB> instance;
		return instance;
	}


	template <typename... Args>
	void init(int maxsize, Args &&...args) 
    {
		std::call_once(onceFlag, &ConnectionPool<DB>::template init_impl<Args...>,
			this, maxsize, std::forward<Args>(args)...);
	}

    /**
    * 获取一个数据库连接
    * @return
    */
    std::shared_ptr<DB> getConnection() 
    {
//        std::cout << "connection" << currentConnectionNum << std::endl;
        try
        {
			std::unique_lock<std::mutex> lock(mutex);//加上互斥锁
			//移除无效连接
			//若连接已经没用了,ping不通了,直接关闭连接,并移除出队列
			while (!connections.empty() && !connections.front()->ping()) {
				connections.front()->disconnect();//关闭无效连接           
				connections.pop();//弹出队
				currentConnectionNum--;
			}

			//进行一番尝试之后,接下来,如果队列不为空,则队首连接是有效连接
			if (!connections.empty()) {
				return popConnection();
			}

			//接下来是队列为空的情况
			//判断是否已经大于最大连接数
			if (currentConnectionNum < maxConnectionNum) {
				//若当前的连接数还没到最大连接数,则创建新的连接
				return createConnection();
			}

			//接下来当前连接数已经达到最大连接数了,无法创建更多的连接,等待一定的时间
			//只有当pred条件为false时调用wait(),才会阻塞当前线程
			if (!conditionVariable.wait_for(lock, std::chrono::seconds(maxWaitTime), [this]() {
				return !connections.empty();
				})) {
				//timeout
				std::cerr << "wait for a connection timeout!!" << std::endl;
				return nullptr;
			}
			//等待成功了,则获取到那个最新的连接
			return popConnection();
        } 
        catch (...)
        {
        }
        return nullptr;
    }

    /**
   * 释放数据库连接
   * @param connection
   */
    void releaseConnection(std::shared_ptr<DB> connection) 
    {
        if (connection != nullptr) {
            std::unique_lock<std::mutex> lock(mutex);//加上互斥锁
            connections.push(connection);
            conditionVariable.notify_one();//释放互斥锁，通知等待线程
        }
    }

    void disconnectAll()
    {
		while (!connections.empty()) {
			connections.front()->disconnect();//关闭无效连接           
			connections.pop();//弹出队
			currentConnectionNum--;
		}
    }

private:
	template <typename... Args>
	void init_impl(int maxsize, Args &&...args) {
		args_ = std::make_tuple(std::forward<Args>(args)...);
		
        maxConnectionNum = maxsize;
		auto conn = std::make_shared<DB>();
		if (conn->connect(std::forward<Args>(args)...)) {
            connections.push(conn);
            currentConnectionNum++;
		}
		/*else {
			throw std::invalid_argument("init failed");
		}*/
	}


    /**
     * 创建一个连接
     * @return
     */
    std::shared_ptr<DB> createConnection() {
		auto conn = std::make_shared<DB>();
		auto fn = [conn](auto... targs) {
			return conn->connect(targs...);
		};
        if (std::apply(fn, args_))
        {
           //记上当前连接数
           currentConnectionNum++;
           return conn;
        }

		return nullptr;
    }

    /**
     * 弹出一个连接,并返回
     * @return
     */
    std::shared_ptr<DB> popConnection() {
        if (connections.empty()) {
            return nullptr;
        }
        auto connection = connections.front();
        connections.pop();
        return connection;
    }

private:
	std::tuple<const char*, const char*, const char*, const char*, int, int> args_;
};

template <typename DB>
class ConnectionGuard 
{
private:
    std::shared_ptr<DB> connection = nullptr;
public:
    ConnectionGuard() 
    {
        connection = ConnectionPool<DB>::instance().getConnection();
    }

    /**
     * 获取一个数据库连接
     * @return
     */
    std::shared_ptr<DB> getConnection() 
    {
        return this->connection;
    }

    /**
     * 析构的时候自动释放数据库连接
     */
    ~ConnectionGuard() 
    {
        ConnectionPool<DB>::instance().releaseConnection(connection);
    }
};