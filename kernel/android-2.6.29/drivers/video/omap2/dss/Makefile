obj-$(CONFIG_OMAP2_DSS) += omapdss.o
omapdss-y := core.o dss.o dpi.o display.o manager.o overlay.o
omapdss-$(CONFIG_OMAP2_DSS_RFBI) += rfbi.o
omapdss-$(CONFIG_OMAP2_DSS_VENC) += venc.o
omapdss-$(CONFIG_OMAP2_DSS_SDI) += sdi.o

ifdef CONFIG_OMAP2_DSS_DSI_MIPI
omapdss-$(CONFIG_OMAP2_DSS_DSI) += dispc_mipi.o
omapdss-$(CONFIG_OMAP2_DSS_DSI) += dsi_mipi.o
else
omapdss-$(CONFIG_OMAP2_DSS) += dispc.o
omapdss-$(CONFIG_OMAP2_DSS_DSI) += dsi.o
endif

omapdss-$(CONFIG_SIL9022) += hdmi.o
