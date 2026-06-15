/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

//
// Created by lianyu on 2022/10/29.
//

#include "storage/buffer/frame.h"
#include "session/session.h"
#include "session/thread_data.h"

FrameId::FrameId(int buffer_pool_id, PageNum page_num) : buffer_pool_id_(buffer_pool_id), page_num_(page_num) {}

bool FrameId::equal_to(const FrameId &other) const
{
  return buffer_pool_id_ == other.buffer_pool_id_ && page_num_ == other.page_num_;
}

bool FrameId::operator==(const FrameId &other) const { return this->equal_to(other); }

size_t FrameId::hash() const { return (static_cast<size_t>(buffer_pool_id_) << 32L) | page_num_; }

int     FrameId::buffer_pool_id() const { return buffer_pool_id_; }
PageNum FrameId::page_num() const { return page_num_; }

string FrameId::to_string() const
{
  stringstream ss;
  ss << "buffer_pool_id:" << buffer_pool_id() << ",page_num:" << page_num();
  return ss.str();
}

////////////////////////////////////////////////////////////////////////////////
static unsigned long current_time()
{
  struct timespec tp;
  clock_gettime(CLOCK_MONOTONIC, &tp);
  return tp.tv_sec * 1000 * 1000 * 1000UL + tp.tv_nsec;
}

/// pin: 增加引用计数，防止页面被淘汰
void Frame::pin()
{
  pin_count_.fetch_add(1);
}

/// unpin: 减少引用计数，返回当前pin_count
int Frame::unpin()
{
  ASSERT(pin_count_.load() > 0,
      "try to unpin a frame that pin count <= 0. this=%p, pin=%d, frameId=%s",
      this, pin_count_.load(), frame_id_.to_string().c_str());

  return pin_count_.fetch_sub(1) - 1;
}

/// access: 更新LRU访问时间，淘汰时选择最久未访问的页面
void Frame::access()
{
  acc_time_ = current_time();
}

void Frame::write_latch() { lock_.lock(); }

void Frame::write_latch(intptr_t xid)
{
  ASSERT(pin_count_.load() > 0,
      "frame lock. write lock failed while pin count is invalid. "
      "this=%p, pin=%d, frameId=%s, xid=%lx",
      this, pin_count_.load(), frame_id_.to_string().c_str(), xid);

  lock_.lock();
}

void Frame::write_unlatch() { lock_.unlock(); }

void Frame::write_unlatch(intptr_t xid)
{
  ASSERT(pin_count_.load() > 0,
      "frame lock. write unlock failed while pin count is invalid."
      "this=%p, pin=%d, frameId=%s, xid=%lx",
      this, pin_count_.load(), frame_id_.to_string().c_str(), xid);

  lock_.unlock();
}

void Frame::read_latch() { lock_.lock_shared(); }

void Frame::read_latch(intptr_t xid)
{
  ASSERT(pin_count_.load() > 0,
      "frame lock. read lock failed while pin count is invalid."
      "this=%p, pin=%d, frameId=%s, xid=%lx",
      this, pin_count_.load(), frame_id_.to_string().c_str(), xid);

  lock_.lock_shared();
}

bool Frame::try_read_latch()
{
  ASSERT(pin_count_.load() > 0,
      "frame try lock. read lock failed while pin count is invalid."
      "this=%p, pin=%d, frameId=%s",
      this, pin_count_.load(), frame_id_.to_string().c_str());

  return lock_.try_lock_shared();
}

void Frame::read_unlatch() { lock_.unlock_shared(); }

void Frame::read_unlatch(intptr_t xid)
{
  ASSERT(pin_count_.load() > 0,
      "frame lock. read unlock failed while pin count is invalid."
      "this=%p, pin=%d, frameId=%s, xid=%lx",
      this, pin_count_.load(), frame_id_.to_string().c_str(), xid);

  lock_.unlock_shared();
}

string Frame::to_string() const
{
  stringstream ss;
  ss << "frame id:" << frame_id().to_string() << ", dirty=" << dirty() << ", pin=" << pin_count()
     << ", lsn=" << lsn() << ", this=" << this;
  return ss.str();
}
