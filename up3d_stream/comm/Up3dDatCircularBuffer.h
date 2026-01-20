#pragma once
#include <deque>
#include <mutex>
#include <condition_variable>

using namespace std;

namespace up3d
{
    struct up3d_dat_buf
    {
        int index;
        bool valid;
        uint32_t type;  // res
        uint32_t width;
        uint32_t height;
        uint32_t bufBytesUsed;
        uint32_t bufSize;
        uint8_t* buf;
    };

    template<typename T>
    class CircularBuffer {
    public:
        CircularBuffer(size_t size) : maxSize(size) { buffer.clear(); }

        void push_back(const T& value) {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this]() { return buffer.size() < maxSize; });
            buffer.push_back(value);
            cv.notify_one();
        }

        T pop_front() {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this]() { return !buffer.empty(); });
            T val = buffer.front();
            buffer.pop_front();
            cv.notify_one();
            return val;
        }

        size_t size() const {
            std::lock_guard<std::mutex> lock(mtx);
            return buffer.size();
        }

        bool empty() const {
            std::lock_guard<std::mutex> lock(mtx);
            return buffer.empty();
        }

    private:
        std::deque<T> buffer;
        size_t maxSize;
        mutable std::mutex mtx;
        std::condition_variable cv;
    };

    /** 
     *  Usage: 
     *  1. struct up3d_dat_buf* pBuf = getBuffer();
     *      used pBuf (eg: fill data to pBuf)
     *  2. pushBuffer(pBuf);
     *  
     *  3. struct up3d_dat_buf* pBuf = popBuffer();
     *      used pBuf (eg: copy data form pBuf)
     *  4. putBuffer(pBuf);
     *  
     */
    class Up3dDatCircularBuffer : private CircularBuffer<struct up3d_dat_buf*>
    {

    public:
        Up3dDatCircularBuffer(size_t bufCnt, size_t bufSize) : CircularBuffer<up3d_dat_buf*>(bufCnt)
        {
            std::unique_ptr<CircularBuffer<struct up3d_dat_buf*>> _up3dDatCulbufIdle(new CircularBuffer<struct up3d_dat_buf*>(bufCnt));
            up3dDatCulbufIdle = std::move(_up3dDatCulbufIdle);

            std::unique_ptr<CircularBuffer<struct up3d_dat_buf*>> _up3dDatCulbufReady(new CircularBuffer<struct up3d_dat_buf*>(bufCnt));
            up3dDatCulbufReady = std::move(_up3dDatCulbufReady);

            bufList = new up3d_dat_buf[bufCnt];
            memset(bufList, 0, sizeof(bufList));
            bufListCnt = bufCnt;
            //printf("bufList:%p bufListCnt:%d\r\n", bufList, bufListCnt);
            for (int i = 0; i < bufListCnt; i++)
            {
                memset(&bufList[i], 0, sizeof(struct up3d_dat_buf));
                bufList[i].index = i;
                bufList[i].bufSize = bufSize;
                bufList[i].buf = new uint8_t[bufList[i].bufSize];
                bufList[i].valid = false;
                up3dDatCulbufIdle->push_back(&bufList[i]);
                //printf("index:%d %p --- %p(buf)\r\n", i, &bufList[i], bufList[i].buf);
            }
        };

        ~Up3dDatCircularBuffer()
        {
            for (int i = 0; i < bufListCnt; i++)
            {
                if (bufList[i].buf) delete bufList[i].buf;
            }
            if (bufList) delete bufList;
        };

        struct up3d_dat_buf* getBuffer(void)
        {
            uesedCnt ++;
            if(uesedCnt > uesedCntMax) uesedCntMax = uesedCnt;
            return up3dDatCulbufIdle->pop_front();
        }

        void putBuffer(struct up3d_dat_buf* buf)
        {
            uesedCnt --;
            buf->valid = false;
            up3dDatCulbufIdle->push_back(buf);
        }

        bool pushBuffer(struct up3d_dat_buf* buf)
        {
            up3dDatCulbufReady->push_back(buf);
            return true;
        }

        struct up3d_dat_buf* popBuffer(void)
        {
            return up3dDatCulbufReady->pop_front();
        }

        int getUesedCntMax(void)
        {
            return uesedCntMax;
        }

        int getUesedCnt(void)
        {
            return uesedCnt;
        }

    private:
        std::unique_ptr<CircularBuffer<struct up3d_dat_buf*>> up3dDatCulbufIdle;
        std::unique_ptr<CircularBuffer<struct up3d_dat_buf*>> up3dDatCulbufReady;
        struct up3d_dat_buf* bufList = NULL;
        int bufListCnt = 0;
        int uesedCnt = 0;
        int uesedCntMax = 0;
    };
};
