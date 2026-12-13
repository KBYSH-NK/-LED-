/*
 サンプルプログラムフォルダ名：GAME_Study
 サンプルプログラムファイル名：main.c
 動作マイコン:H8/3048F-ONE(HD64F3048BF25V)
 動作周波数：25MHz

 このプログラムの概要：
 このプログラムはマイコン修了課題の予習プログラムです。
*/
typedef unsigned char	u_char;
typedef unsigned long	u_long;
typedef unsigned int	u_int;

#include <stdio.h>
#include "main.h"
#include "lcd.h"
//ヘッダファイル追加
#include <math.h>
#include <time.h>
#include <stdlib.h>
#include<string.h>

/*========================================
  ゲーム状態
========================================*/
/*
 * ゲームが現在どの状態なのかを管理する。
 *
 * STATE_WAIT     : スタート待ち
 * STATE_GAME     : ゲーム中
 * STATE_GAMEOVER : ゲーム終了後
 */
typedef enum {
    STATE_WAIT,
    STATE_GAME,
    STATE_GAMEOVER
} GameState;



// ﾌﾟﾛﾄﾀｲﾌﾟ宣言
void p4_init(void);
void p5_init(void);
void p8_init(void);
void pA_init(void);
void pB_init(void);
u_char sw1_read(void);
u_char sw2_read(void);
void portA_on( u_char bit );
void portA_off( u_char bit );
void wait( u_char loop );
void itu2_init(void);
void buzz_on(void);
void buzz_off(void);
void ena_int(void);

void main(void);				

extern void itu0_init(void);
extern void start_clock(void);
extern void stop_clock(void);
extern void sleep_ms(u_long time);
extern void lcd_init( void );
extern void lcd_location( int x, int y );
extern void lcd_string( char *s );
extern void lcd_char( char c );
extern void lcd_clear( void );
extern void lcd_dispctrl( u_char dsp, u_char csr, u_char bnk );
extern u_char lcd_blon( void );
extern u_long	tclock;

// ﾌﾟﾛﾄﾀｲﾌﾟ宣言 追加
void initialization(void); //初期化をひとまとめに
void wait_process(void); //「待ち」ですること
void game_process(void); //「ゲーム中」にすること
void gameover_process(void); //「ゲームオーバー」ですること
void game_start(void); //ゲーム開始ですること
void scan_led(u_char row); //2ms間隔ですること
u_char gohyaku(u_char cntfl); //500ms間隔ですること
void initialization_mini(void); //初期化ミニ(使用やめた)
void sayuido(void); //左右移動
void init_tsuika(void); //初期化(２回目以降のプレイ用)
void led_zero(void); //LED点灯データゼロに

/*========================================
  グローバル変数
========================================*/
// 外部変数宣言
u_char	porta=0;
// 外部変数追加
GameState game_state;	//現在のゲーム状態
u_char ext1table[8] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};//EXT1配列
u_char row=0;		//2msごとにすることのループカウンタ
u_char timdi;		//ディスプレイ用タイマー
u_char patt[4]={0x03,0x0c,0x30,0xc0};//出現ドットの４パターン
u_char patt_i;//上の配列のインデックス(乱数用) 0 1 2 3 数が大きいと左
u_char tokuten[3];//LCD得点表示用変数 
u_char tokutenw=0, old_tokutenw=0xffff;//LCD得点関係
u_char skip;//真下検知フラグ
u_char skip_flg=0;//左右移動していいかを判断するフラグ(0ならしてよい)

//ﾀﾞｲﾅﾐｯｸ制御のための変数と配列宣言
	u_char  sftdy=0x01,sftfl=0,cntfl=0,i,sw1flg=OFF,sw3flg=OFF,
	fall[8]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};//落下ﾃﾞｰﾀ
	u_char falli, fallj;	//使っていないが念のため残す
	u_char stac[8]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};//堆積ﾃﾞｰﾀ
	u_char stacw[8]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};//堆積ﾃﾞｰﾀw
	u_long  timdy,timfl;	//ﾀﾞｲﾅﾐｯｸと落下ﾀｲﾏｰ
	
/************************************************************************
 * 関数名
 *		void p4_init(void)
 * 機能
 *	Port4を初期化する
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void p4_init(void)
{
	P4DDR = P4DIR;	//P4ﾃﾞｰﾀﾃﾞｨﾚｸｼｮﾝｾｯﾄ
}
/************************************************************************
 * 関数名
 *		void p5_init(void)
 * 機能
 *	Port5を初期化する
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void p5_init(void)
{
	P5DDR = P5DIR;	//P5ﾃﾞｰﾀﾃﾞｨﾚｸｼｮﾝｾｯﾄ
}
/************************************************************************
 * 関数名
 *		void p8_init(void)
 * 機能
 *	Port8を初期化する(CS2ｱｻｰﾄ)
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void p8_init(void)
{
	//P8はCSと共用
	P8DDR = CS;	//CS1,CS2ｱｻｰﾄ
}
/************************************************************************
 * 関数名
 *		void pA_init(void)
 * 機能
 *	PortAを初期化する
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void pA_init(void)
{
	PADDR = PADIR;	//PAﾃﾞｰﾀﾃﾞｨﾚｸｼｮﾝｾｯﾄ
}
/************************************************************************
 * 関数名
 *		void pB_init(void)
 * 機能
 *	PortBを初期化する
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void pB_init(void)
{
	PBDDR = PBDIR;	//PBﾃﾞｰﾀﾃﾞｨﾚｸｼｮﾝｾｯﾄ
}
/************************************************************************
 * 関数名
 *		u_char sw1_read(void)
 * 機能
 *	SW1の状態を読む
 *	引数	：なし							
 *	戻り値	：1:押された 0:押されていない							
 ************************************************************************/
u_char sw1_read(void)
{
	if( ~P5DR & SW1 )return( ON );	//押されている
		else return( OFF );	//押されていない
}
/************************************************************************
 * 関数名						
 *		u_char sw3_read(void)			
 * 機能
 *	SW3の状態を読む								
 *	引数	：なし							
 *	戻り値	：0:押されていない	1:押されている							
 ************************************************************************/
u_char sw3_read(void)
{
	if( ~PADR & SW3 )return( ON );	//押されている
		else return( OFF );	//押されていない
}
/************************************************************************
 * 関数名
 *		portA_on(u_char bit)			
 * 機能								
 *	ﾎﾟｰﾄAの引数で指定したbitをｾｯﾄ。
 *	引数	：PA0～PA2の任意ﾋﾞｯﾄ				
 *	戻り値	：なし							
 ************************************************************************/
void portA_on(u_char bit)
{
	porta |= bit;	//変数portaを更新(指定bitのみｾｯﾄ)
	PADR = porta;	//PADRへ書き込み
}
/************************************************************************
 * 関数名
 *		portA_off(u_char bit)			
 * 機能								
 *	ﾎﾟｰﾄAの引数で指定したbitをﾘｾｯﾄ。
 *	引数	：PA0～PA2の任意ﾋﾞｯﾄ				
 *	戻り値	：なし							
 ************************************************************************/
void portA_off(u_char bit)
{
	porta &= ~bit;	//変数portaを更新(指定bitのみﾘｾｯﾄ)
	PADR = porta;	//PADRへ書き込み
}
/************************************************************************
 * 関数名
 *		void wait(u_char loop)			
 * 機能								
 *	短時間ウエイト
 *	引数	：ﾙｰﾌﾟ回数							
 *	戻り値	：なし							
 ************************************************************************/
void wait(u_char loop)
{
u_int i=0;
	while( i < loop ){	//引数に達するまでﾙｰﾌﾟ
		i++;			//ｲﾝｸﾘﾒﾝﾄ
	}
}
/************************************************************************
 * 関数名 							
 *		void itu2_init(void)			
 * 機能								
 *	ITU2(Buzzer)を初期化
 *	引数	：なし							
 *	戻り値	：なし							
 ************************************************************************/
void itu2_init(void)
{
	TMDR = T2_TMDR;		//ch2はPWMﾓｰﾄﾞ
	T2_TCR  = T2_SET;	//25MHz/8でｶｳﾝﾄ,GRBのｺﾝﾍﾟｱﾏｯﾁでTCNT2ｸﾘｱ
	T2_GRB = FD;		//GRA2へ周期設定
	T2_GRA = FD / 2;	//ﾃﾞｭｰﾃｨｰ比50%に固定
}
/************************************************************************
 * 関数名	 							
 *		void buzz_on(void)			
 * 機能								
 *	ﾌﾞｻﾞｰを鳴らす
 *	引数	：なし							
 *	戻り値	：なし							
 ************************************************************************/
void buzz_on(void)
{
	TSTR |= T2_START;	//ﾊﾟﾙｽ出力ｽﾀｰﾄ
}
/************************************************************************
 * 関数名	 							
 *		void buzz_off(void)			
 * 機能								
 *	ﾌﾞｻﾞｰを止める
 *	引数	：なし							
 *	戻り値	：なし							
 ************************************************************************/
void buzz_off(void)
{
	TSTR &= ~T2_START;	//ITU2ﾊﾟﾙｽ出力停止
}
/************************************************************************
 * 関数名
 *	 	void ena_int(void)
 * 機能
 *	割り込み許可
 *	引数	：なし
 *	戻り値	：なし
 ************************************************************************/
void ena_int(void)
{
	#asm	ANDC	#H'7F, CCR	;割り込み許可
}

// 関数 追加

/*========================================
  LEDデータを0に
========================================*/
/*
 * LEDデータを0に
 */
void led_zero(void)
{
    memset(fall, 0, sizeof(fall));   	//命令スッキリ化
	memset(stac, 0, sizeof(stac));   	//命令スッキリ化
	//memset(EXT2, 0, sizeof(EXT2));
	
	/*									//スッキリ化前 ※参考のため残す
	fall[0]=0x00;
	fall[1]=0x00;
	fall[2]=0x00;
	fall[3]=0x00;
	fall[4]=0x00;
	fall[5]=0x00;
	fall[6]=0x00;
	fall[7]=0x00;
	
	stac[0]=0x00;						//堆積ﾃﾞｰﾀ
	stac[1]=0x00;
	stac[2]=0x00;
	stac[3]=0x00;
	stac[4]=0x00;
	stac[5]=0x00;
	stac[6]=0x00;
	stac[7]=0x00;
	*/
}

/*===============================================
  初期化追加分 ゲーム２回目以降にも対応する初期化
=================================================*/
/*
 * 初期化の追加分 ゲーム２回目以降にも対応
 */
void init_tsuika(void)
{
    timdy = tclock;			//タイマーリセット
	timfl = tclock;			//タイマーリセット
	timdi = tclock;			//タイマーリセット
	
	EXT2 = 0x00;			//EXT2をゼロに
	led_zero();				//LEDデータを0に
	tokutenw = 0;			//スコアを0に
	row = 0;				//カウンタrowを0に
	cntfl = 0;				//カウンタcntflを0に
}

/*=======================================
  左右移動
========================================*/
/*
 * sw3を押すと左に、sw1を押すと右に移動
 */
void sayuido(void)
{
    if(sw3_read()==ON && sw3flg==OFF){    //sw3オン かつ sw3フラグオフ
		if(patt_i !=3 && skip_flg != 1){  //出現ドットパターンのインデックスが
										  //３以外で かつ スキップフラグが
										  //立っていないとき
			patt_i++;					  //インデックスをインクリメント
			sw3flg = ON;				  //sw3フラグをオンに
		}
	}
	if(sw3_read()==OFF && sw3flg==ON)sw3flg = OFF;//sw3オフ かつ sw3フラグオン
												  //sw3フラグをオフに
	
	if(sw1_read()==ON && sw1flg==OFF){    //sw1オン かつ sw1フラグオフ
		if(patt_i != 0 && skip_flg != 1){ //出現ドットパターンのインデックスが
										  //１以外で かつ スキップフラグが
										  //立っていないとき
			patt_i--;					  //インデックスをデクリメント
			sw1flg = ON;				  //sw1フラグをオンに
		}
	}
	if(sw1_read()==OFF &&sw1flg==ON)sw1flg = OFF;//sw1オフ かつ sw1フラグオン
												 //sw1フラグをオフに
}

/*================================================
  500ms落下サイクル ※配列データを順に前にシフト
==================================================*/
/*
 * 500ms落下サイクル ※配列データを順に前にシフト
 */
u_char gohyaku(u_char cntfl)
{
	skip_flg = 0;					//左右移動フラグをリセット
	switch(cntfl){
    	case 0:
    		patt_i = rand() % 4; 	//0～3のランダム数生成
    		
    		fall[7] = patt[patt_i];	//ランダムに発生させる
    		fall[0] = 0x00;
    		if(stac[6] & patt[patt_i+1])skip_flg = 1;//堆積部分に潜り込まない
    						  		 //移動予定先と重なるようならフラグ立てる
    		if(stac[6] & patt[patt_i-1])skip_flg = 1;//堆積部分に潜り込まない
    								 //移動予定先と重なるようならフラグ立てる
    		if(fall[7] & stac[6]){			//下に堆積があれば
    			stac[7] = stac[7] | fall[7];//落下データを堆積データに加える
    			game_state = STATE_GAMEOVER;//「GAMEOVER」に遷移
    		}
    		break;
    	case 1:
    		fall[6] = patt[patt_i];	//落下データに出現ドットパターンを代入
    		fall[7] = 0x00;			//一つ上のデータをゼロに
    		if(stac[5] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[5] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[6] & stac[5]){					 	//case 0と同様
    			stac[6] = stac[6] | fall[6];			//case 0と同様
    			skip = 7;								//真下検知フラグ
    			return skip;
    		}
    		break;
    	case 2:						
    		fall[5] = patt[patt_i];						//case 1と同様
    		fall[6] = 0x00;								//case 1と同様
    		if(stac[4] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[4] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[5] & stac[4]) {						//case 0と同様
    			stac[5] = stac[5] | fall[5];			//case 0と同様
    			skip = 7;								//case 1と同様
    			return skip;
    		}
    		break;
    	case 3:
    		fall[4] = patt[patt_i];						//case 1と同様
    		fall[5] = 0x00;								//case 1と同様
    		if(stac[3] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[3] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[4] & stac[3]){						//case 0と同様
    		    stac[4] = stac[4] | fall[4];			//case 0と同様
    		    skip = 7;								//case 1と同様
    			return skip;
    		}
    		break;
    	case 4:
    		fall[3] = patt[patt_i];						//case 1と同様
    		fall[4] = 0x00;								//case 1と同様
    		if(stac[2] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[2] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[3] & stac[2]){						//case 0と同様
    			stac[3] = stac[3] | fall[3];			//case 0と同様
    			skip = 7;								//case 1と同様
    			return skip;
    		}
    		break;
    	case 5:
    		fall[2] = patt[patt_i];						//case 1と同様
    		fall[3] = 0x00;								//case 1と同様
    		if(stac[1] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[1] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[2] & stac[1]){						//case 0と同様
    			stac[2] = stac[2] | fall[2];			//case 0と同様
    			skip = 7;								//case 1と同様
    			return skip;
    		}
    		break;
    	case 6:
    		fall[1] = patt[patt_i];						//case 1と同様
    		fall[2] = 0x00;								//case 1と同様
    		if(stac[0] & patt[patt_i+1])skip_flg = 1;	//case 0と同様
    		if(stac[0] & patt[patt_i-1])skip_flg = 1;	//case 0と同様
    		if(fall[1] & stac[0]){						//積み重ねありのとき
    			stac[1] = stac[1] | fall[1];			//堆積させる
    			skip = 7;								//case 1と同様
    			return skip;
    		}
    		break;
    	case 7:
    		fall[0] = patt[patt_i];			//落下データは上から継承
    		fall[1] = 0x00;					//一つ上を消す
    		stac[0] = stac[0] | fall[0];	//堆積させる
    		if(stac[0]==0xff){	  //最下段以外のすべてのstac[1～7]を一段下げる
    							  //※順番が大事！
    			tokutenw++;		  //得点カウンタをインクリメント
    			stac[0] = stac[1];			//上から８行目に７行目を
    			stac[1] = stac[2];			//上から７行目に６行目を
    			stac[2] = stac[3];			//上から６行目に５行目を
    			stac[3] = stac[4];			//上から５行目に４行目を
    			stac[4] = stac[5];			//上から４行目に３行目を
    			stac[5] = stac[6];			//上から３行目に２行目を
    			stac[6] = stac[7];			//上から２行目に１行目を
    		}
    		break;
    	default:
    		break;
    }
}

/*========================================
  2msサイクル出力 ※固定/いじらない
========================================*/
/*
 * 2msサイクル出力 ※固定/いじらない
 */
void scan_led(u_char row)	
{
	sayuido();								//	左右移動信号処理
    switch(row){
    	case 0:
    		EXT1 = 0x80;					//上から１行目
    		EXT2 = fall[7] | stac[7] ;		//落下データと堆積データを合成
    		break;
    	case 1:
    		EXT1 = 0x40;					//上から２行目
    		EXT2 = fall[6] | stac[6];		//落下データと堆積データを合成
    		break;
    	case 2:
    		EXT1 = 0x20;					//上から３行目
    		EXT2 = fall[5] | stac[5];		//落下データと堆積データを合成
    		break;
    	case 3:
    		EXT1 = 0x10;					//上から４行目
    		EXT2 = fall[4] | stac[4];		//落下データと堆積データを合成
    		break;
    	case 4:
    		EXT1 = 0x08;					//上から５行目
    		EXT2 = fall[3] | stac[3];		//落下データと堆積データを合成
    		break;
    	case 5:
    		EXT1 = 0x04;					//上から６行目
    		EXT2 = fall[2] | stac[2];		//落下データと堆積データを合成
    		break;
    	case 6:
    		EXT1 = 0x02;					//上から７行目
    		EXT2 = fall[1] | stac[1];		//落下データと堆積データを合成
    		break;
    	case 7:
    		EXT1 = 0x01;					//上から８行目
    		EXT2 = fall[0] | stac[0];		//落下データと堆積データを合成
    		break;
    	default:
    		break;
    }
}

/*========================================
  ゲーム開始
========================================*/
/*
 * STARTが押されたときにゲームを開始する。
 */
void game_start(void)
{
	/*-------------ブザー２回-------------*/
    buzz_on();					//ブザーオン
	sleep_ms(20);				//0.02秒間
	buzz_off();					//ブザーオフ
	
	sleep_ms(100);				//0.1秒間

	buzz_on();					//ブザーオン
	sleep_ms(20);				//0.02秒間
	buzz_off();					//ブザーオフ
	/*------------------------------------*/
	
	game_state = STATE_GAME;	//「GAME」に遷移
}

/*========================================
  ゲームオーバー処理
========================================*/

/*
 * STATE_GAMEOVERのときに実行される。
 *
 * 最終スコアを表示したまま、
 * STARTまたはRESETを待つ。
 */
void gameover_process(void)
{
	/*---------------ブザー３回---------------*/
    buzz_on();						//ブザーオン
	sleep_ms(20);					//0.02秒間
	buzz_off();						//ブザーオフ
	
	sleep_ms(100);					//0.1秒間

	buzz_on();						//ブザーオン
	sleep_ms(20);					//0.02秒間
	buzz_off();						//ブザーオフ
	
	sleep_ms(100);					//0.1秒間
	
	buzz_on();						//ブザーオン
	sleep_ms(20);					//0.02秒間
	buzz_off();						//ブザーオフ
	/*----------------------------------------*/
	
	EXT2 = 0x00;					//EXT2出力をゼロに
	led_zero();						//LED点灯データをゼロに
	
	game_state = STATE_WAIT;		//「スタート待ち」に遷移
	
}

/*========================================
  ゲーム中の処理
========================================*/
/*
 * STATE_GAMEのときに実行される。
 *
 * ゲーム中に必要な処理をまとめている。
 */
void game_process(void)
{
	if(tclock - timdy >= 2){		//2msごとに ※ダイナミック制御
    	timdy = tclock;				//タイマーリセット
    	scan_led(row);				//LED出力
    	
    	row++;						//８回のループ
    	if(row >= 8){
    		row = 0;
    	}
    }
    
    if(tclock - timfl >= 500 / (tokutenw+1)){		//500msごとに ※落下間隔
    												//落下間隔は得点の逆数倍に
    												//得点が上がるほど速くなる
    	timfl = tclock;				//タイマーリセット
    	gohyaku(cntfl);				//500msごとの動作
    	
    	if(skip == 7){			   //真下堆積フラグオンならば
    		cntfl = 7;			   //LEDを最上段から落下させる(タイミング変化)
    		skip = 0;			   //真下堆積フラグオフに
    	}
    	cntfl++;
    	if(cntfl >= 8){				//８回のループ
    		cntfl = 0;
    	}
    }
    
    //sleep_ms(1000);					//デバッグ用
    //printf("row : %d\n", row);		//デバッグ用
    //sleep_ms(1000);					//デバッグ用
	
	//if(tclock - timdi >= 5000){			//5000msごとに ※LCD表示 (改善前)
	if(tokutenw != old_tokutenw){			//得点が更新されたら (改善後)
    	timdi = tclock;						
    	lcd_location( 0, 0 );				//表示位置設定
		lcd_string( "START" );				//表示出力(上行)
		
		lcd_location( 0, 1 );				//表示位置設定
		lcd_string( "SCORE:" );				//表示出力(下行)
		
		sprintf(tokuten,"%02d",tokutenw);	//得点書き込み
		lcd_location(9, 1);					//表示位置設定
		lcd_string(tokuten);				//表示出力(下行)
		old_tokutenw = tokutenw;			//旧得点リセット
    }
}

/*========================================
  待機中の処理
========================================*/
/*
 * STATE_WAITのときに実行される。
 *
 * STARTが押されるまでゲームを開始しない。
 */
void wait_process(void)
{
    lcd_location( 0, 0 );			//表示位置設定
	lcd_string( "READY" );			//表示出力(上行)
    if (sw1_read() && sw3_read()){	// SW1とSW3が同時に押されたらゲーム開始
    	init_tsuika();				//ゲーム２回目以降にも対応した初期化
        game_start();				//ゲーム開始ですること
    }
}

/*========================================
  初期化まとめ
========================================*/
/*
/* --- 初期化まとめ --- */
void initialization(void){
//I/Oﾎﾟｰﾄ初期化
	p4_init();			//ﾎﾟｰﾄ4初期化
	p5_init();			//ﾎﾟｰﾄ5初期化
	p8_init();			//ﾎﾟｰﾄ8初期化
	pA_init();			//ﾎﾟｰﾄA初期化
	pB_init();			//ﾎﾟｰﾄB初期化
//ITU0(TBC)初期化
	itu0_init();		//ITU0初期化
	ena_int();			//全割り込み許可
	start_clock();		//TBCｽﾀｰﾄ
//ITU2(Buzzer)初期化	//乱数の初期化(乱数パターンを変える)
	itu2_init();
//LCD初期化
	lcd_init();			//LCD初期化
	lcd_blon();			//ﾊﾞｯｸﾗｲﾄON
	lcd_clear();		//画面ｸﾘｱ
	lcd_dispctrl( DSP_ON, CSR_OFF, BNK_OFF );	//ﾃﾞｨｽﾌﾟﾚｲｺﾝﾄﾛｰﾙ
	
	lcd_location( 0, 0 );			//表示位置設定
	lcd_string( "READY" );			//表示出力(上桁)
	//lcd_location( 0, 1 );			//表示位置設定
	//lcd_string( "ｼｭｳﾘｮｳｶﾀﾞｲ" );		//表示出力(下桁)
//追加
	srand((unsigned int)tclock); 	//乱数の初期化(乱数パターンを変える)
									//起動中１回だけ実行
	game_state = STATE_WAIT;		//「WAIT」に遷移
}

/*--------デバッグ用----------------------------
sleep_ms(1000);					//デバッグ用
printf("row : %d\n", row);		//デバッグ用
sleep_ms(1000);					//デバッグ用
----------------------------------------------*/

/************************************************************************
 * 関数名	 
 *	void main(void)			
 * 機能								
 *	MAINプログラム							
 ************************************************************************/
 void main(void)				
{
	initialization();					//初期化処理をまとめる

	while( 1 ){
		switch (game_state)				//ゲームの状態を確認
        {
            case STATE_WAIT:			//スタート待ち
                wait_process();
            	break;

            case STATE_GAME:			//ゲーム中
                game_process();
                break;

            case STATE_GAMEOVER:		//ゲーム終了
                gameover_process();
                break;
        }
	}
}

