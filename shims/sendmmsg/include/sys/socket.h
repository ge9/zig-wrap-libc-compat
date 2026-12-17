#ifndef ZIG_MMSG_DECL
#define ZIG_MMSG_DECL

/* MSG_WAITFORONE があれば本物のヘッダーが mmsghdr も recvmmsg/sendmmsg も宣言している。
   無いときだけ（古い FreeBSD の sysroot）自前で定義・宣言する */
#ifndef MSG_WAITFORONE
#define MSG_WAITFORONE 0x00080000
struct timespec;
struct mmsghdr {
    struct msghdr msg_hdr;
    unsigned int  msg_len;
};
__BEGIN_DECLS
ssize_t recvmmsg(int, struct mmsghdr *, size_t, int, const struct timespec *);
ssize_t sendmmsg(int, struct mmsghdr *, size_t, int);
__END_DECLS
#endif

#endif
