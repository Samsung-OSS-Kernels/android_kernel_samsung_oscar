/* This file is subject to the terms and conditions of the GNU General
 * Public License. See the file "COPYING" in the main directory of this
 * archive for more details.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */


#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/platform_device.h>
#include <linux/input.h>
#include <linux/jiffies.h>
#include <mach/gpio.h>
#include <mach/hardware.h>
#include <mach/mux.h>

static int __devinit power_key_driver_probe(struct platform_device *plat_dev);
static irqreturn_t powerkey_press_handler(int irq_num, void * dev);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
static irqreturn_t voldnkey_press_handler(int irq_num, void * dev);
#endif

ssize_t gpiokey_pressed_show(struct device *dev, struct device_attribute *attr, char *buf)
{
  unsigned int key_press_status=0;
  key_press_status = gpio_get_value(OMAP_GPIO_KEY_PWRON);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  key_press_status += !gpio_get_value(OMAP_GPIO_KEY_VOLDN);
#endif
  return sprintf(buf, "%u\n", key_press_status);
}

static DEVICE_ATTR(gpiokey_pressed, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, gpiokey_pressed_show, NULL);
  
static irqreturn_t powerkey_press_handler(int irq_num, void * dev)
{
  struct input_dev *ip_dev = (struct input_dev *)dev;
  int key_press_status=0; 

  if(!ip_dev){
    dev_err(ip_dev->dev.parent,"Input Device not allocated\n");
    return IRQ_HANDLED;
  }
  
  key_press_status = gpio_get_value(OMAP_GPIO_KEY_PWRON);

  if( key_press_status < 0 ){
    dev_err(ip_dev->dev.parent,"Failed to read GPIO value\n");
    return IRQ_HANDLED;
  }
  
  input_report_key(ip_dev,KEY_POWER,key_press_status);
  input_sync(ip_dev);
  dev_dbg(ip_dev->dev.parent,"Sent KEY_POWER event = %d\n",key_press_status);
  printk("[PWR-KEY] KEY_POWER event = %d\n",key_press_status);
  return IRQ_HANDLED;
}

#ifdef CONFIG_INPUT_HARD_RESET_KEY
static irqreturn_t voldnkey_press_handler(int irq_num, void * dev)
{
  struct input_dev *ip_dev = (struct input_dev *)dev;
  int key_press_status=0; 

  if(!ip_dev){
    dev_err(ip_dev->dev.parent,"Input Device not allocated\n");
    return IRQ_HANDLED;
  }
  
  key_press_status = !gpio_get_value(OMAP_GPIO_KEY_VOLDN);
  
  if( key_press_status < 0 ){
    dev_err(ip_dev->dev.parent,"Failed to read GPIO value\n");
    return IRQ_HANDLED;
  }
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV <= HALO_REV01)
  input_report_key(ip_dev,KEY_VOLUMEDOWN,key_press_status);
#else
  input_report_key(ip_dev,KEY_HOME,key_press_status);
#endif
  input_sync(ip_dev);
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV <= HALO_REV01)
  dev_dbg(ip_dev->dev.parent,"Sent KEY_VOLUMEDOWN event = %d\n",key_press_status);
  printk("Sent KEY_VOLUMEDOWN event = %d\n",key_press_status);
#else
  dev_dbg(ip_dev->dev.parent,"Sent KEY_HOME event = %d\n",key_press_status);
  printk("Sent KEY_HOME event = %d\n",key_press_status);
#endif
  return IRQ_HANDLED;
}
#endif

static int __devinit power_key_driver_probe(struct platform_device *plat_dev)
{
  struct input_dev *power_key=NULL;
  int pwr_key_irq=-1, err=0;

  struct kobject *gpiokey;
  gpiokey = kobject_create_and_add("gpiokey", NULL);
  if (!gpiokey) {
    printk("Failed to create sysfs(gpiokey)!\n");
    return -ENOMEM;
  }
  if (sysfs_create_file(gpiokey, &dev_attr_gpiokey_pressed.attr)< 0)
  printk("Failed to create device file(%s)!\n", dev_attr_gpiokey_pressed.attr.name);

  pwr_key_irq = platform_get_irq(plat_dev, 0);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  int voldn_key_irq = -1;
  voldn_key_irq = platform_get_irq(plat_dev, 1);
  if(pwr_key_irq <= 0 || voldn_key_irq <= 0){
    dev_err(&plat_dev->dev,"failed to map the power key to an IRQ %d & %d\n",pwr_key_irq, voldn_key_irq);
    err = -ENXIO;
    return err;
  }
#else
  if(pwr_key_irq <= 0 ){
    dev_err(&plat_dev->dev,"failed to map the power key to an IRQ %d\n",pwr_key_irq);
    err = -ENXIO;
    return err;
  }
#endif
  power_key = input_allocate_device();
  if(!power_key)
  {
    dev_err(&plat_dev->dev,"failed to allocate an input devd %d \n",pwr_key_irq);
    err = -ENOMEM;
    return err;
  }
  err = request_irq(pwr_key_irq, &powerkey_press_handler ,IRQF_TRIGGER_FALLING|IRQF_TRIGGER_RISING,
                    "power_key_driver",power_key);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  err |= request_irq(voldn_key_irq, &voldnkey_press_handler ,IRQF_TRIGGER_FALLING|IRQF_TRIGGER_RISING,
                    "power_key_driver",power_key);
#endif
  if(err) {
#ifdef CONFIG_INPUT_HARD_RESET_KEY
    dev_err(&plat_dev->dev,"failed to request an IRQ handler for num %d & %d\n",pwr_key_irq, voldn_key_irq);
#else
    dev_err(&plat_dev->dev,"failed to request an IRQ handler for num %d\n",pwr_key_irq);
#endif
    goto free_input_dev;
  }

  /* Let the power key wake the system */

  dev_dbg(&plat_dev->dev,"\n Power Key Drive:Assigned IRQ num %d SUCCESS \n",pwr_key_irq);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV <= HALO_REV01)
  dev_dbg(&plat_dev->dev,"\n VOL_DN Key Drive:Assigned IRQ num %d SUCCESS \n",voldn_key_irq);
#else
  dev_dbg(&plat_dev->dev,"\n HOME Key Drive:Assigned IRQ num %d SUCCESS \n",voldn_key_irq);
#endif
#endif
  /* register the input device now */
  input_set_capability(power_key, EV_KEY, KEY_POWER);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV <= HALO_REV01)
  input_set_capability(power_key, EV_KEY, KEY_VOLUMEDOWN);
#else
  input_set_capability(power_key, EV_KEY, KEY_HOME);
#endif
#endif
  power_key->name = "power_key_driver";
  power_key->phys = "power_key_driver/input0";
  power_key->dev.parent = &plat_dev->dev;
  platform_set_drvdata(plat_dev, power_key);

  err = input_register_device(power_key);
  if (err) {
    dev_err(&plat_dev->dev, "power key couldn't be registered: %d\n", err);
    goto release_irq_num;
  }
 
  return 0;

release_irq_num:
  free_irq(pwr_key_irq,NULL); //pass devID as NULL as device registration failed 

free_input_dev:
  input_free_device(power_key);

return err;

}

static int __devexit power_key_driver_remove(struct platform_device *plat_dev)
{
  struct input_dev *ip_dev= platform_get_drvdata(plat_dev);
  int pwr_key_irq=0;
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  int voldn_key_irq=0;
#endif

  pwr_key_irq = platform_get_irq(plat_dev,0);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  voldn_key_irq = platform_get_irq(plat_dev,1);
#endif
  free_irq(pwr_key_irq,ip_dev);
#ifdef CONFIG_INPUT_HARD_RESET_KEY
  free_irq(voldn_key_irq,ip_dev);
#endif

  input_unregister_device(ip_dev);

  return 0;
}
struct platform_driver power_key_driver_t = {
        .probe          = &power_key_driver_probe,
        .remove         = __devexit_p(power_key_driver_remove),
        .driver         = {
                .name   = "power_key_device", 
                .owner  = THIS_MODULE,
        },
};

static int __init power_key_driver_init(void)
{
        return platform_driver_register(&power_key_driver_t);
}
module_init(power_key_driver_init);

static void __exit power_key_driver_exit(void)
{
        platform_driver_unregister(&power_key_driver_t);
}
module_exit(power_key_driver_exit);

MODULE_ALIAS("platform:power key driver");
MODULE_DESCRIPTION("board zeus power key");
MODULE_LICENSE("GPL");
