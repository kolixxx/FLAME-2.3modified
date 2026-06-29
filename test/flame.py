#!/usr/bin/python

import time
import datetime
import socket,struct
import random

def time2ms(timeHR): 
  return int(time.mktime(time.strptime(timeHR,'%Y-%m-%d %H:%M:%S'))) * 1000

def ms2time(timeMS):
  return datetime.datetime.utcfromtimestamp((int(timeMS/1000)))
 
def ip2int(ipstr):
  return struct.unpack('!L',socket.inet_aton(ipstr))[0]
  
def int2ip(ipint):
  return socket.inet_ntoa(struct.pack('!L',ipint))

# Constants
UDP = 17
TCP = 6

# returns value selected randomly from p with prob p
def ran(v,p):
  choice = random.random()
  for i in range(len(v)):
    choice = choice - p[i]
    if choice <= 0:
      return v[i]    

class Flow:
      
  def __init__(self, addr, dstAddr, port, dstPort, dPkts, dOctets, start, end, flags, prot):
    self.addr = addr
    self.dstAddr = dstAddr
    self.port = port
    self.dstPort = dstPort
    self.dPkts = dPkts
    self.dOctets = dOctets
    self.start = start
    self.end = end 
    self.flags = flags
    self.prot = prot
                              
  def displayFlow(self):
    print '%-10d %-10d %-10d %-10d %-10d %-10d %-10d %-10d %-10d %-10d' % \
      (self.addr, self.dstAddr, self.port, self.dstPort, self.dPkts, self.dOctets, self.start, self.end, self.flags, self.prot)

  def displayFlowHR(self):
    print '%-15s %-15s %-10d %-10d %-10d %-10d %-15s %-15s %-10d %-10d' % \
      (int2ip(self.addr), int2ip(self.dstAddr), self.port, self.dstPort, self.dPkts, self.dOctets, ms2time(self.start), ms2time(self.end), self.flags, self.prot)