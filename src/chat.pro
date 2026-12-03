TEMPLATE = subdirs

SUBDIRS = server client

# 说明：common/ 下只有头文件（协议封装），两个子工程各自包含，无需单独编译
