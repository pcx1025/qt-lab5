TEMPLATE = subdirs
CONFIG  += ordered

SUBDIRS = ChatServer ChatClient

ChatServer.file = ChatServer/ChatServer.pro
ChatClient.file = ChatClient/ChatClient.pro
