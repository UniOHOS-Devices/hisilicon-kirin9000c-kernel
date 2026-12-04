// SPDX-License-Identifier: GPL-2.0-only
/*
 * ion_compat.c - minimal ION compatibility layer over dma-buf.
 *
 * The L420x UOS kernel (5.10.97-arm64-desktop-full) has
 * CONFIG_DMA_SHARED_BUFFER but neither CONFIG_ION nor CONFIG_DMABUF_HEAPS.
 * The OpenHarmony libdmabufheap.z.so expects the ION ioctl ABI at /dev/ion.
 * This module implements a small ION device on top of the exported
 * dma_buf_* symbols and provides system, system-uncached and dma heaps.
 *
 * Supported ioctls: ALLOC / FREE / MAP / SHARE / IMPORT / SYNC /
 * CUSTOM(HEAP_QUERY).
 *
 * This is an optional bring-up module, not a replacement for the upstream
 * ION subsystem. It is not required by the current DRM dumb-buffer path.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/scatterlist.h>
#include <linux/dma-buf.h>
#include <linux/idr.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/pfn.h>
#include <asm/pgtable.h>

#define ION_IOC_MAGIC 'I'

typedef int ion_user_handle_t;

struct ion_allocation_data {
	__u64 len;		/* +0  */
	__u32 heap_id_mask;	/* +8  ION v4 ABI; older ABI used align here */
	__u32 flags;		/* +12 */
	__u32 fd;		/* +16 output: allocated dma-buf fd */
	__u32 unused;		/* +20 legacy handle, unused in v4 */
};

struct ion_fd_data {
	ion_user_handle_t handle;
	int fd;
};

struct ion_handle_data {
	ion_user_handle_t handle;
};

struct ion_custom_data {
	unsigned int cmd;
	unsigned long arg;
};

struct ion_heap_data {
	char name[32];
	__u32 type;
	__u32 heap_id;
	__u32 reserved0;
	__u32 reserved1;
	__u32 reserved2;
};

struct ion_heap_query {
	__u32 cnt;
	__u32 reserved0;
	__aligned_u64 heaps;
	__u32 reserved1;
	__u32 reserved2;
};

#define ION_IOC_ALLOC		_IOWR(ION_IOC_MAGIC, 0, struct ion_allocation_data)
#define ION_IOC_FREE		_IOWR(ION_IOC_MAGIC, 1, struct ion_handle_data)
#define ION_IOC_MAP		_IOWR(ION_IOC_MAGIC, 2, struct ion_fd_data)
#define ION_IOC_SHARE		_IOWR(ION_IOC_MAGIC, 4, struct ion_fd_data)
#define ION_IOC_IMPORT		_IOWR(ION_IOC_MAGIC, 5, struct ion_fd_data)
#define ION_IOC_SYNC		_IOW(ION_IOC_MAGIC, 7, struct ion_fd_data)
#define ION_IOC_CUSTOM		_IOW(ION_IOC_MAGIC, 6, struct ion_custom_data)
#define ION_IOC_HEAP_QUERY	_IOWR(ION_IOC_MAGIC, 8, struct ion_heap_query)

#define ION_HEAP_TYPE_SYSTEM	1
#define ION_HEAP_TYPE_DMA	5

/* ---- heap definitions ---- */
struct ion_heap_desc {
	const char *name;
	unsigned int type;
	bool uncached;
};

static const struct ion_heap_desc ion_heaps[] = {
	{ "ion-system",          ION_HEAP_TYPE_SYSTEM, false },
	{ "ion-system-uncached", ION_HEAP_TYPE_SYSTEM, true  },
	{ "ion-dma",             ION_HEAP_TYPE_DMA,    false },
	{ "system",              ION_HEAP_TYPE_SYSTEM, false },
	{ "system-uncached",     ION_HEAP_TYPE_SYSTEM, true  },
};
#define ION_HEAP_COUNT ARRAY_SIZE(ion_heaps)

/* ---- buffer ---- */
struct ion_buffer {
	struct page **pages;	/* array of individual pages */
	unsigned long n_pages;
	size_t len;
	bool uncached;
	struct sg_table *sgt;
};

/* ---- handle ---- */
struct ion_handle {
	int id;
	struct dma_buf *dmabuf;
};

static DEFINE_IDR(ion_idr);
static DEFINE_MUTEX(ion_lock);

static int ion_mmap(struct dma_buf *dmabuf, struct vm_area_struct *vma)
{
	struct ion_buffer *buf = dmabuf->priv;
	unsigned long size = vma->vm_end - vma->vm_start;
	unsigned long off = vma->vm_pgoff;
	unsigned long n, i;
	pgprot_t prot;
	int ret;

	if (off >= buf->n_pages)
		return -EINVAL;
	if (size > buf->len - (off << PAGE_SHIFT))
		return -EINVAL;

	prot = vma->vm_page_prot;
	if (buf->uncached)
		prot = pgprot_writecombine(prot);

	n = size >> PAGE_SHIFT;
	for (i = 0; i < n; i++) {
		ret = remap_pfn_range(vma, vma->vm_start + (i << PAGE_SHIFT),
				      page_to_pfn(buf->pages[off + i]),
				      PAGE_SIZE, prot);
		if (ret)
			return ret;
	}
	return 0;
}

static struct sg_table *ion_map_dma_buf(struct dma_buf_attachment *attach,
				       enum dma_data_direction dir)
{
	struct ion_buffer *buf = attach->dmabuf->priv;

	if (dma_map_sg_attrs(attach->dev, buf->sgt->sgl, buf->sgt->nents, dir,
			     DMA_ATTR_SKIP_CPU_SYNC) <= 0)
		return ERR_PTR(-ENOMEM);
	return buf->sgt;
}

static void ion_unmap_dma_buf(struct dma_buf_attachment *attach,
			      struct sg_table *sgt,
			      enum dma_data_direction dir)
{
	dma_unmap_sg_attrs(attach->dev, sgt->sgl, sgt->nents, dir,
			   DMA_ATTR_SKIP_CPU_SYNC);
}

static void ion_release(struct dma_buf *dmabuf)
{
	struct ion_buffer *buf = dmabuf->priv;
	unsigned long i;

	if (!buf)
		return;
	if (buf->sgt) {
		sg_free_table(buf->sgt);
		kfree(buf->sgt);
	}
	for (i = 0; i < buf->n_pages; i++)
		__free_pages(buf->pages[i], 0);
	kvfree(buf->pages);
	kfree(buf);
}

static int ion_begin_cpu_access(struct dma_buf *dmabuf,
				enum dma_data_direction dir)
{
	return 0;
}

static int ion_end_cpu_access(struct dma_buf *dmabuf,
			      enum dma_data_direction dir)
{
	return 0;
}

static const struct dma_buf_ops ion_dma_buf_ops = {
	.map_dma_buf		= ion_map_dma_buf,
	.unmap_dma_buf		= ion_unmap_dma_buf,
	.release		= ion_release,
	.begin_cpu_access	= ion_begin_cpu_access,
	.end_cpu_access		= ion_end_cpu_access,
	.mmap			= ion_mmap,
};

/* ---- allocation ---- */
static struct dma_buf *ion_alloc_buffer(size_t len, unsigned int heap_mask)
{
	struct ion_buffer *buf;
	struct dma_buf_export_info exp_info = { };
	struct dma_buf *dmabuf;
	gfp_t gfp = GFP_KERNEL | __GFP_ZERO | __GFP_NOWARN;
	unsigned long n_pages = len >> PAGE_SHIFT;
	unsigned long i;
	bool uncached = false;

	for (i = 0; i < ION_HEAP_COUNT; i++) {
		if (heap_mask & BIT(i)) {
			uncached = ion_heaps[i].uncached;
			break;
		}
	}

	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	buf->len = len;
	buf->uncached = uncached;
	buf->n_pages = n_pages;
	buf->pages = kvmalloc_array(n_pages, sizeof(struct page *), GFP_KERNEL);
	if (!buf->pages) {
		kfree(buf);
		return ERR_PTR(-ENOMEM);
	}

	for (i = 0; i < n_pages; i++) {
		buf->pages[i] = alloc_pages(gfp, 0);
		if (!buf->pages[i]) {
			while (i--)
				__free_pages(buf->pages[i], 0);
			kvfree(buf->pages);
			kfree(buf);
			return ERR_PTR(-ENOMEM);
		}
	}

	buf->sgt = kzalloc(sizeof(*buf->sgt), GFP_KERNEL);
	if (!buf->sgt || sg_alloc_table_from_pages(buf->sgt, buf->pages,
						   n_pages, 0, len, GFP_KERNEL)) {
		kfree(buf->sgt);
		for (i = 0; i < n_pages; i++)
			__free_pages(buf->pages[i], 0);
		kvfree(buf->pages);
		kfree(buf);
		return ERR_PTR(-ENOMEM);
	}

	exp_info.exp_name = "ion-compat";
	exp_info.owner = THIS_MODULE;
	exp_info.ops = &ion_dma_buf_ops;
	exp_info.size = len;
	exp_info.flags = O_RDWR | O_CLOEXEC;
	exp_info.priv = buf;

	dmabuf = dma_buf_export(&exp_info);
	if (IS_ERR(dmabuf)) {
		sg_free_table(buf->sgt);
		kfree(buf->sgt);
		for (i = 0; i < n_pages; i++)
			__free_pages(buf->pages[i], 0);
		kvfree(buf->pages);
		kfree(buf);
		return dmabuf;
	}
	return dmabuf;
}

static struct ion_handle *ion_handle_create(struct dma_buf *dmabuf)
{
	struct ion_handle *h;
	int id;

	h = kzalloc(sizeof(*h), GFP_KERNEL);
	if (!h)
		return ERR_PTR(-ENOMEM);

	mutex_lock(&ion_lock);
	id = idr_alloc(&ion_idr, h, 1, 0, GFP_KERNEL);
	mutex_unlock(&ion_lock);
	if (id < 0) {
		kfree(h);
		return ERR_PTR(id);
	}
	h->id = id;
	h->dmabuf = dmabuf;
	return h;
}

/*
 * Return a referenced dma_buf, not the handle itself.  Another thread can
 * remove and free the handle through ION_IOC_FREE after the lock is dropped,
 * so returning the handle pointer would leave a use-after-free window.
 */
static struct dma_buf *ion_handle_get(int id)
{
	struct ion_handle *h;
	struct dma_buf *dmabuf = NULL;

	mutex_lock(&ion_lock);
	h = idr_find(&ion_idr, id);
	if (h) {
		dmabuf = h->dmabuf;
		get_dma_buf(dmabuf);
	}
	mutex_unlock(&ion_lock);
	return dmabuf;
}

static void ion_handle_put(struct ion_handle *h)
{
	dma_buf_put(h->dmabuf);
}

/* ---- ioctl ---- */
static long ion_ioctl_alloc(unsigned long arg)
{
	struct ion_allocation_data data;
	struct dma_buf *dmabuf;
	size_t len;
	unsigned int mask;
	int fd;

	if (copy_from_user(&data, (void __user *)arg, sizeof(data)))
		return -EFAULT;

	len = (size_t)data.len;
	if (len == 0 || len > (256UL << 20))
		return -EINVAL;
	len = PAGE_ALIGN(len);

	/* ION v4 ABI: heap_id_mask is at +8. The old ABI had align at +8 and
	 * the heap mask at +12, so fall back to flags when the mask is empty.
	 */
	mask = data.heap_id_mask;
	if ((mask & ((1U << ION_HEAP_COUNT) - 1)) == 0)
		mask = data.flags;

	dmabuf = ion_alloc_buffer(len, mask);
	if (IS_ERR(dmabuf))
		return PTR_ERR(dmabuf);

	/* dma_buf_fd takes over this reference; the client releases it with
	 * close(fd).
	 */
	fd = dma_buf_fd(dmabuf, O_CLOEXEC);
	if (fd < 0) {
		dma_buf_put(dmabuf);
		return fd;
	}

	data.fd = (__u32)fd;
	data.unused = 0;
	if (copy_to_user((void __user *)arg, &data, sizeof(data)))
		return -EFAULT;
	return 0;
}

static long ion_ioctl_free(unsigned long arg)
{
	struct ion_handle_data data;
	struct ion_handle *h;

	if (copy_from_user(&data, (void __user *)arg, sizeof(data)))
		return -EFAULT;

	mutex_lock(&ion_lock);
	h = idr_find(&ion_idr, data.handle);
	if (h)
		idr_remove(&ion_idr, h->id);
	mutex_unlock(&ion_lock);

	if (!h)
		return -EINVAL;

	ion_handle_put(h);
	kfree(h);
	return 0;
}

static long ion_ioctl_map(unsigned long arg)
{
	struct ion_fd_data data;
	struct dma_buf *dmabuf;
	long ret = 0;

	if (copy_from_user(&data, (void __user *)arg, sizeof(data)))
		return -EFAULT;

	dmabuf = ion_handle_get(data.handle);
	if (!dmabuf)
		return -EINVAL;

	data.fd = dma_buf_fd(dmabuf, O_CLOEXEC);
	if (data.fd < 0) {
		ret = data.fd;
		data.fd = -1;
		dma_buf_put(dmabuf);
	}
	if (copy_to_user((void __user *)arg, &data, sizeof(data)))
		return -EFAULT;
	return ret;
}

static long ion_ioctl_import(unsigned long arg)
{
	struct ion_fd_data data;
	struct dma_buf *dmabuf;
	struct ion_handle *h;
	long ret = 0;

	if (copy_from_user(&data, (void __user *)arg, sizeof(data)))
		return -EFAULT;

	dmabuf = dma_buf_get(data.fd);
	if (IS_ERR(dmabuf))
		return PTR_ERR(dmabuf);

	h = ion_handle_create(dmabuf);
	if (IS_ERR(h)) {
		dma_buf_put(dmabuf);
		return PTR_ERR(h);
	}
	dma_buf_put(dmabuf);

	data.handle = h->id;
	if (copy_to_user((void __user *)arg, &data, sizeof(data)))
		ret = -EFAULT;
	return ret;
}

static long ion_heap_query(unsigned long arg)
{
	struct ion_heap_query q;
	struct ion_heap_data *heaps = NULL;
	unsigned int i, n;

	if (copy_from_user(&q, (void __user *)arg, sizeof(q)))
		return -EFAULT;

	n = min_t(unsigned int, q.cnt, ION_HEAP_COUNT);
	if (n && q.heaps) {
		heaps = kcalloc(n, sizeof(*heaps), GFP_KERNEL);
		if (!heaps)
			return -ENOMEM;
		for (i = 0; i < n; i++) {
			strscpy(heaps[i].name, ion_heaps[i].name,
				sizeof(heaps[i].name));
			heaps[i].type = ion_heaps[i].type;
			heaps[i].heap_id = i;
		}
		if (copy_to_user((void __user *)q.heaps, heaps,
				 n * sizeof(*heaps))) {
			kfree(heaps);
			return -EFAULT;
		}
		kfree(heaps);
	}
	q.cnt = ION_HEAP_COUNT;
	if (copy_to_user((void __user *)arg, &q, sizeof(q)))
		return -EFAULT;
	return 0;
}

static long ion_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct ion_custom_data cdata;

	switch (cmd) {
	case ION_IOC_ALLOC:
		return ion_ioctl_alloc(arg);
	case ION_IOC_FREE:
		return ion_ioctl_free(arg);
	case ION_IOC_MAP:
	case ION_IOC_SHARE:
		return ion_ioctl_map(arg);
	case ION_IOC_IMPORT:
		return ion_ioctl_import(arg);
	case ION_IOC_SYNC:
		return 0;
	case ION_IOC_HEAP_QUERY:
		return ion_heap_query(arg);
	case ION_IOC_CUSTOM:
		if (copy_from_user(&cdata, (void __user *)arg, sizeof(cdata)))
			return -EFAULT;
		if (cdata.cmd == ION_IOC_HEAP_QUERY)
			return ion_heap_query(cdata.arg);
		return -EINVAL;
	default:
		pr_debug("ion_compat: unknown ioctl 0x%x\n", cmd);
		return -ENOTTY;
	}
}

static const struct file_operations ion_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= ion_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= ion_ioctl,
#endif
};

static struct miscdevice ion_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "ion",
	.fops	= &ion_fops,
	.mode	= 0666,
};

static int __init ion_compat_init(void)
{
	int ret = misc_register(&ion_misc);

	if (ret) {
		pr_err("ion_compat: misc_register failed %d\n", ret);
		return ret;
	}
	pr_info("ion_compat: /dev/ion ready, heaps=%zu\n", ION_HEAP_COUNT);
	return 0;
}

static void __exit ion_compat_exit(void)
{
	misc_deregister(&ion_misc);
	idr_destroy(&ion_idr);
	pr_info("ion_compat: unloaded\n");
}

MODULE_IMPORT_NS(DMA_BUF);

module_init(ion_compat_init);
module_exit(ion_compat_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Minimal ION compatibility shim over dma-buf for kernels without CONFIG_ION");
