#
# Makefile
#-L/home/gec/freetype-2.12.1/tmp/lib -I/home/gec/freetype-2.12.1/tmp/include/freetype2
CC = arm-linux-gcc
LVGL_DIR_NAME ?= lvgl
LVGL_DIR ?= ${shell pwd}
CFLAGS ?= -O3 -g0 -I$(LVGL_DIR)/usrLib  -I$(LVGL_DIR)/ -I$(LVGL_DIR)/usrCode -Wall  -std=gnu99
# 添加libcurl和OpenSSL支持（ARM平台）
# 如果交叉编译工具链中已包含这些库，取消下面的注释并设置正确的路径
# CURL_INC = -I/path/to/arm-linux-curl/include
# SSL_INC = -I/path/to/arm-linux-openssl/include
# CFLAGS += $(CURL_INC) $(SSL_INC)
LDFLAGS ?=  -L$(LVGL_DIR)/usrLib -lm -lfreetype
LDFLAGS += -lcurl -lssl -lcrypto -lz -lpthread -ldl
# 添加libcurl和OpenSSL链接库（ARM平台）
# 如果交叉编译工具链中已包含这些库，取消下面的注释并设置正确的路径
# CURL_LIB = -L/path/to/arm-linux-curl/lib -lcurl
# SSL_LIB = -L/path/to/arm-linux-openssl/lib -lssl -lcrypto
# LDFLAGS += $(CURL_LIB) $(SSL_LIB)
# 如果使用系统库（需要ARM设备上已安装），使用以下方式：
LDFLAGS += -lcurl
BIN = demo


#Collect the files to compile
USRCODESRC = ${shell find $(LVGL_DIR)/usrCode -name '*.c'}
MAINSRC = ./main.c

include $(LVGL_DIR)/lvgl/lvgl.mk
include $(LVGL_DIR)/lv_drivers/lv_drivers.mk

CSRCS +=$(LVGL_DIR)/mouse_cursor_icon.c 

OBJEXT ?= .o

AOBJS = $(ASRCS:.S=$(OBJEXT))
COBJS = $(CSRCS:.c=$(OBJEXT))

MAINOBJ = $(MAINSRC:.c=$(OBJEXT))
USRCODEOBJ=$(USRCODESRC:.c=$(OBJEXT))

SRCS = $(ASRCS) $(CSRCS) $(MAINSRC) $(USRCODESRC)
OBJS = $(AOBJS) $(COBJS)

## MAINOBJ -> OBJFILES


all: default

%.o: %.c
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "CC $<"
    
default: $(AOBJS) $(COBJS) $(MAINOBJ) $(USRCODEOBJ)
	$(CC) -o $(BIN) $(MAINOBJ) $(AOBJS) $(COBJS) $(USRCODEOBJ) $(LDFLAGS)

clean: 
	rm -f $(BIN) $(AOBJS) $(COBJS) $(MAINOBJ) $(USRCODEOBJ)

send:
	scp demo root@192.168.47.97:/gzx
