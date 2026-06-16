/* 
 * Script for GNU linker.
 * Describes layout of sections, location of stack.
 *
 * In this case vectors are at location 0 (reset @ 0x08)
 *
 * +------------+  0x00400020
 * data         |
 * end
 * |(heap)      |
 * .            .
 * .            .
 * |(heap limit)|
 *
 * |- - - - - - |
 * stack bottom    256k
 * +------------+  
 *
 * +------------+  0x0000000
 * |vectors     |
 * |            |
 * |------------+
 * |text        |  
 * |data        |
 * |            |  1024k
 * +------------+
 */


/* Split memory into area for vectors and ram */
MEMORY
{
	flash  (rx) : ORIGIN = 0x0010000, LENGTH = 2M - 68k
	itcm   (rwx): ORIGIN = 0x003F0000, LENGTH = 16k
	ram    (rw!x): ORIGIN = 0x00400100, LENGTH = 256k - 0x100
}

OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_vector_start);
_vector_start = ORIGIN(flash);

SECTIONS
{
/* vectors go to vectors region */
	. = ORIGIN(flash);
	.vectors : 
	{ 
		KEEP(*(*.vectors))
		KEEP( *(*.boot))
	} > flash

/* instructions go to the text region*/

    . = ORIGIN(itcm);
    .itcm.code ALIGN(8) :
    {
        /* itcm 8KB code */
        *(.text.intc_hdl_entry)
        *(.text.intc_irq)
        *(.text.intc_fiq)
        *(.text.bk_timer_isr)
        *(.text.power_save_wakeup_isr)
        *(.text.bmsg_rx_sender)
        *(.text.bmsg_null_sender)
        *(.text.fclk_get_tick)
        *(.text.flash_read_sr)
        *(.text.flash_write_sr)
        *(.text.flash_clr_qwfr)
        *(.text.set_flash_protect)
        *(.text.flash_read)
        *(.text.flash_read_data)
        *(.text.flash_set_qe)
        *(.text.flash_set_qwfr)
        *(.text.flash_set_line_mode*)
        *(.text.flash_get_line_mode)
        *(.text.flash_write)
        *(.text.flash_ctrl)
        *(.text.power_save_dtim_wake)
        *(.text.sctrl_fix_dpll_div)
        *(.text.flash_get_id)
        *(.text.enter_sleep)
        *(.text.vTaskSuspendAll)
        *(.text.xTaskGetTickCount)
        *(.text.xTaskGetTickCountFromISR)
        *(.text.vTaskStepTick)
        *(.text.xTaskIncrementTick)
        *(.text.xTaskResumeAll)
        *(.text.vTaskSwitchContext)
        *(.text.vApplicationIdleHook)
        *(.text.platform_is_in_irq_context)
        *(.text.platform_is_in_fiq_context)
        *(.text.platform_is_in_interrupt_context)
        *(.text.portENABLE_IRQ)
        *(.text.portENABLE_FIQ)
        *(.text.portDISABLE_FIQ)
        *(.text.portDISABLE_IRQ)
        *(.text.vPortEnterCritical)
        *(.text.vPortExitCritical)
        *(.text.flash_bypass_op_write)
        *(.text.flash_bypass_op_read)
        *(.text.bk_sim_uart_send_byte)
        *(.text.timer_delay_us)
        *(.text.bk_sim_uart_rx)
    } > itcm AT>flash
    _itcmcode_flash_begin = LOADADDR(.itcm.code);
    _itcmcode_ram_begin = ADDR(.itcm.code);
    _itcmcode_ram_end = _itcmcode_ram_begin + SIZEOF(.itcm.code);

    . = ALIGN(0x8);
/* code, instructions.for example: i=i+1; */
	.text : 
	{
	    *(.text)
	    *(.text.*)
	    *(.stub)
	    /* .gnu.warning sections are handled specially by elf32.em.  */
	    *(.gnu.warning)
	    *(.gnu.linkonce.t*)
	    *(.glue_7t) *(.glue_7)
	} > flash	

/* read only data.for example: const int rom_data[3]={1,2,3}; */
	.rodata ALIGN(8) : 
	{
		*(.rodata)
		*(.rodata.*)
		*(.gnu.linkonce.r*)
	} > flash


    __exidx_start = .;
	.ARM.exidx :
	{
		*(.ARM.exidx*)
		*(.gnu.linkonce.armexidx.*)
	} > flash
    __exidx_end = .;

	. = ORIGIN(ram);
/* globals.for example: int ram_data[3]={4,5,6}; */		/* VMA in RAM, but keep LMA in flash */
	_begin_data = .;
	.data :
	{
	    *(.data .data.*)
	    *(.sdata) 
	    *(*ts2.data *ts2.data.*)
	    *(*ts2.sdata )
	    *(.gnu.linkonce.d*)
    	SORT(CONSTRUCTORS)
    } >ram AT>flash
        _end_data = .;
	
	/* Loader will copy data from _flash_begin to _ram_begin..ram_end */
	_data_flash_begin = LOADADDR(.data);
	_data_ram_begin = ADDR(.data);
	_data_ram_end = .;

/* uninitialized data section - global   int i; */
	.bss ALIGN(8):
	{
		_bss_start = .;
		*boot_handlers.O(.bss .bss.* .scommon .sbss .dynbss COMMON)
		*(.bss .bss.*)
		*(.scommon)
		*(.sbss)
		*(.dynbss)
		*(COMMON)
		*(*ts2.bss *ts2.bss.*)
	    *(*ts2.scommon)
	    *(*ts2.sbss)
	    *(*ts2.dynbss)
		
	   /* Align here to ensure that the .bss section occupies space up to
	      _end.  Align after .bss to ensure correct alignment even if the
	      .bss section disappears because there are no input sections.  */
	   . = ALIGN(32 / 8);
		_bss_end = .;
	} > ram						/* in RAM */

	. = ALIGN (8);
	_empty_ram = .;

/* This symbol defines end of code/data sections. Heap starts here. */
	PROVIDE(end    	  = .);
	
	
    /***********************************************************************/
	. = __exidx_end + SIZEOF(.data);
	_A_ADDR = .;
	. = _A_ADDR + 4096;
	. = ALIGN(0x8);
    .ty_text_section ALIGN(0x20) :
    {
        _ty_section_start = .;
		
		/* this is for c++ global constructor init */
		PROVIDE_HIDDEN (__init_array_start = .);
		KEEP (*(SORT(*ts2.init_array.*)))
		KEEP (*(*ts2.init_array*))
		PROVIDE_HIDDEN (__init_array_end = .);

		_ty_section_caa_end = .;
        *(*ts2.text *ts2.text*)
		_ty_section_text_end = .;
		*(*ts2.rodata *ts2.rodata*)
		_ty_section_end = .;
    } >flash
	ty_section_size = SIZEOF(.ty_text_section);
	ty_sega_size = _A_ADDR - 0x10000;
	ty_segb_start_addr = _ty_section_start - 0x10000;
	/***********************************************************************/
	
	/***********************************************************************/
	_ATE_ADDR = .;
	. = _ATE_ADDR;
	. = ALIGN(0x8);
    .ate_text_section ALIGN(0x1000) :
    {
        _ate_section_start = .;
                
                /* this is for c++ global constructor init */
                PROVIDE_HIDDEN (__init_array_start = .);
                KEEP (*(SORT(*ate.init_array.*)))
                KEEP (*(*ate.init_array*))
                PROVIDE_HIDDEN (__init_array_end = .);

                _ate_section_caa_end = .;
        *(*ate.text *ate.text*)
                _ate_section_text_end = .;
                *(*ate.rodata *ate.rodata*)
                _ate_section_end = .;
    } >flash
	ate_section_size = SIZEOF(.ate_text_section); 

	ty_app_firmware_sz = _ate_section_end - 0x10000;
	
	/***********************************************************************/
	
	

}
 GROUP(
   libgcc.a
   libg.a
   libc.a
   libm.a
   libnosys.a
 )
